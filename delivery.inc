<?php
/** Delivery telemetry and domain guardrails. No claim of inbox delivery. */
function HELLO_deliverySchema()
{
    global $_TABLES;
    return "CREATE TABLE IF NOT EXISTS {$_TABLES['hello_delivery']} (
        event_id int unsigned NOT NULL auto_increment,
        domain varchar(253) CHARACTER SET ascii NOT NULL,
        outcome varchar(24) NOT NULL,
        hello_id int NOT NULL default 0,
        uid int NOT NULL default 0,
        recorded int unsigned NOT NULL,
        fingerprint char(64) DEFAULT NULL,
        PRIMARY KEY (event_id),
        UNIQUE KEY fingerprint (fingerprint),
        KEY domain_time (domain, recorded),
        KEY recorded (recorded)
    ) ENGINE=MyISAM";
}

function HELLO_deliveryReady()
{
    static $ready = null;
    if ($ready === null) {
        $ready = (bool) DB_query(HELLO_deliverySchema(), 1);
    }
    return $ready;
}

function HELLO_deliveryDomain($email)
{
    $pos = strrpos($email, '@');
    return $pos === false ? '' : strtolower(trim(substr($email, $pos + 1)));
}

function HELLO_deliveryPolicy()
{
    global $_TABLES;
    $defaults = array('limit' => 60, 'threshold' => 3, 'pause' => 3600);
    foreach ($defaults as $key => $default) {
        $value = DB_getItem($_TABLES['vars'], 'value', "name='hello_delivery_$key'");
        if ($value !== false && $value !== null && $value !== '') {
            $defaults[$key] = max(0, (int) $value);
        }
    }
    return $defaults;
}

function HELLO_domainBlocked($state, $policy, $now = null)
{
    if ($now === null) {
        $now = time();
    }
    return ($policy['limit'] > 0 && $state['attempts'] >= $policy['limit'])
        || ($policy['threshold'] > 0 && $state['until'] > $now);
}

function HELLO_deliveryState($policy)
{
    global $_TABLES;
    $now = time();
    $hour = $now - 3600;
    $window = $now - max(3600, $policy['pause'] + 3600);
    $res = DB_query("SELECT domain,
        SUM(CASE WHEN recorded > $hour AND outcome IN ('accepted','submit_failed') THEN 1 ELSE 0 END) AS attempts,
        SUM(CASE WHEN recorded > $hour AND outcome IN ('spam','policy','temporary','submit_failed') THEN 1 ELSE 0 END) AS rejects,
        MAX(CASE WHEN outcome IN ('spam','policy','temporary','submit_failed') THEN recorded ELSE 0 END) AS last_reject
        FROM {$_TABLES['hello_delivery']} WHERE recorded > $window GROUP BY domain", 1);
    if (!$res) {
        return false;
    }
    $states = array();
    while ($row = DB_fetchArray($res)) {
        $until = 0;
        if ($policy['threshold'] > 0 && $row['last_reject'] > 0) {
            // Count failures in the hour preceding the latest failure, so a
            // cooldown longer than one hour does not expire prematurely.
            $domain = DB_escapeString($row['domain']);
            $last = (int) $row['last_reject'];
            $start = $last - 3600;
            $count = (int) DB_getItem($_TABLES['hello_delivery'], 'COUNT(*)',
                "domain='$domain' AND recorded > $start AND recorded <= $last AND outcome IN ('spam','policy','temporary','submit_failed')");
            if ($count >= $policy['threshold']) {
                $until = $last + $policy['pause'];
            }
        }
        $states[$row['domain']] = array('attempts' => (int) $row['attempts'], 'rejects' => (int) $row['rejects'], 'until' => $until);
    }
    return $states;
}

function HELLO_classifyDelivery($diagnostic)
{
    if (preg_match('/spam|unsolicited/i', $diagnostic)) {
        return 'spam';
    }
    if (preg_match('/\b5\.7\.\d+\b|too many errors|blocked|blacklist|policy/i', $diagnostic)) {
        return 'policy';
    }
    if (preg_match('/\b5\.1\.1\b|user unknown|no such user|mailbox does not exist/i', $diagnostic)) {
        return 'invalid';
    }
    if (preg_match('/\b4\d\d\b|\b4\.\d+\.\d+\b/i', $diagnostic)) {
        return 'temporary';
    }
    return 'unknown';
}

function HELLO_logDelivery($domain, $outcome, $hello_id = 0, $uid = 0, $fingerprint = null)
{
    global $_TABLES;
    $domain = DB_escapeString($domain);
    $outcome = DB_escapeString($outcome);
    $hash = $fingerprint === null ? 'NULL' : "'" . DB_escapeString($fingerprint) . "'";
    $now = time();
    return (bool) DB_query("INSERT IGNORE INTO {$_TABLES['hello_delivery']} (domain,outcome,hello_id,uid,recorded,fingerprint)
        VALUES ('$domain','$outcome'," . (int) $hello_id . "," . (int) $uid . ",$now,$hash)", 1);
}

function HELLO_unsubscribeHash($email, $test)
{
    return md5($email . 'fFersh66' . ($test ? ':test' : ''));
}

function HELLO_testUnsubscribeHeaders($uid, $email, $scope)
{
    global $_CONF;
    $url = $_CONF['site_url'] . '/hello/unsubscribe.php?h=' . HELLO_unsubscribeHash($email, true)
        . '&u=' . (int) $uid . '&hid=0&scope=' . ($scope === 'digest' ? 'digest' : 'campaign') . '&test=1';
    return array('List-Unsubscribe' => '<' . $url . '>', 'List-Unsubscribe-Post' => 'List-Unsubscribe=One-Click');
}

/** Parse an administrative domain list. Reject invalid tokens rather than
 * silently widening a campaign's intended audience. */
function HELLO_parseDomains($value)
{
    if (!is_string($value)) {
        return false;
    }
    $domains = array();
    foreach (preg_split('/[\s,;]+/', strtolower(trim($value)), -1, PREG_SPLIT_NO_EMPTY) as $domain) {
        if (strlen($domain) > 253 || !preg_match('/^(?:[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?\.)+[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?$/D', $domain)) {
            return false;
        }
        $domains[$domain] = $domain;
    }
    return array_values($domains);
}

function HELLO_suspendedDomains()
{
    global $_HE_CONF;
    return HELLO_parseDomains(isset($_HE_CONF['suspended_domains']) ? $_HE_CONF['suspended_domains'] : '');
}

function HELLO_domainSuspended($email)
{
    $domains = HELLO_suspendedDomains();
    return $domains === false || in_array(HELLO_deliveryDomain($email), $domains, true);
}

function HELLO_domainAllowed($email, $mode = 'all', $domains = array())
{
    if (HELLO_domainSuspended($email) || !is_array($domains)) {
        return false;
    }
    $matched = in_array(HELLO_deliveryDomain($email), $domains, true);
    switch ($mode) {
        case 'all': return true;
        case 'exclude': return !$matched;
        case 'include': return $matched;
        default: return false;
    }
}

/** Normalize submitted selection; false means invalid and must not send. */
function HELLO_domainSelection($vars)
{
    $mode = isset($vars['domain_mode']) ? $vars['domain_mode'] : 'all';
    $raw = isset($vars['domain_list']) ? $vars['domain_list'] : '';
    $domains = HELLO_parseDomains($raw);
    if (!in_array($mode, array('all','exclude','include'), true) || $domains === false
        || ($mode !== 'all' && !$domains) || HELLO_suspendedDomains() === false) {
        return false;
    }
    return array('domain_mode' => $mode, 'domain_list' => implode(', ', $domains));
}

/** Native Geeklog configuration navigation (POST, not a GET link). */
function HELLO_configurationForm($group, $label)
{
    global $_CONF;
    if (!SEC_inGroup('Root')) {
        return '';
    }
    $url = htmlspecialchars($_CONF['site_admin_url'] . '/configuration.php', ENT_QUOTES, 'UTF-8');
    return '<form class="plugin-admin-nav__form" method="post" action="' . $url . '">'
        . '<input type="hidden" name="conf_group" value="' . htmlspecialchars($group, ENT_QUOTES, 'UTF-8') . '" />'
        . '<button class="plugin-admin-nav__item" type="submit">' . htmlspecialchars($label, ENT_QUOTES, 'UTF-8') . '</button></form>';
}

function HELLO_domainWarning()
{
    global $_CONF, $LANG_HELLO01;
    $domains = HELLO_suspendedDomains();
    if ($domains === array()) {
        return '';
    }
    $message = $domains === false ? $LANG_HELLO01['domain_invalid']
        : sprintf($LANG_HELLO01['domain_suspended'], htmlspecialchars(implode(', ', $domains), ENT_QUOTES, 'UTF-8'));
    return '<div class="hello-domain-warning"><p role="alert"><strong>' . $message
        . '</strong></p>' . HELLO_configurationForm('hello', $LANG_HELLO01['domain_config']) . '</div>';
}

function HELLO_domainFields($vars)
{
    global $LANG_HELLO01;
    $mode = isset($vars['domain_mode']) && is_string($vars['domain_mode']) ? $vars['domain_mode'] : 'all';
    $raw = isset($vars['domain_list']) && is_string($vars['domain_list']) ? $vars['domain_list'] : '';
    $html = '<fieldset><legend>' . $LANG_HELLO01['domain_filter'] . '</legend><select name="domain_mode" aria-label="' . $LANG_HELLO01['domain_filter'] . '">';
    foreach (array('all','exclude','include') as $key) {
        $html .= '<option value="' . $key . '"' . ($key === $mode ? ' selected="selected"' : '') . '>' . $LANG_HELLO01['domain_' . $key] . '</option>';
    }
    return $html . '</select> <label>' . $LANG_HELLO01['domain_list'] . ' <input type="text" name="domain_list" value="'
        . htmlspecialchars($raw, ENT_QUOTES, 'UTF-8') . '" placeholder="free.fr, orange.fr" /></label></fieldset>';
}

/** Classify an otherwise eligible audience, with global suspension taking precedence. */
function HELLO_domainCounts($emails, $selection)
{
    $counts = array('total'=>0, 'global'=>0, 'local'=>0, 'final'=>0);
    $domains = HELLO_parseDomains($selection['domain_list']);
    foreach ($emails as $email) {
        ++$counts['total'];
        if (HELLO_domainSuspended($email)) {
            ++$counts['global'];
        } elseif (!HELLO_domainAllowed($email, $selection['domain_mode'], $domains)) {
            ++$counts['local'];
        } else {
            ++$counts['final'];
        }
    }
    return $counts;
}

function HELLO_domainCountsHtml($counts)
{
    global $LANG_HELLO01;
    return '<p role="status"><strong>' . sprintf($LANG_HELLO01['domain_counts'],
        $counts['total'], $counts['global'], $counts['local'], $counts['final']) . '</strong></p>';
}

/** Bind confirmation to current recipient set and submitted composition. */
function HELLO_domainConfirmation($vars, $recipients)
{
    unset($vars['domain_confirm'], $vars['send_email'], $vars['sendit']);
    if (defined('CSRF_TOKEN')) { unset($vars[CSRF_TOKEN]); }
    ksort($vars);
    sort($recipients, SORT_STRING);
    return hash('sha256', serialize(array($vars, $recipients, HELLO_suspendedDomains())));
}
