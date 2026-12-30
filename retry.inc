<?php
/** Per-recipient snapshots and manually approved recovery campaigns. */
function HELLO_retrySchema()
{
    global $_TABLES;
    return "CREATE TABLE IF NOT EXISTS {$_TABLES['hello_retry']} (
        original_id int NOT NULL,
        uid int NOT NULL,
        address_hash char(64) CHARACTER SET ascii NOT NULL,
        sender varchar(100) NOT NULL default '',
        subject varchar(100) NOT NULL default '',
        priority tinyint NOT NULL default 0,
        body MEDIUMBLOB NULL,
        archived int unsigned NOT NULL default 0,
        rejection varchar(24) NOT NULL default '',
        retry_id int NOT NULL default 0,
        PRIMARY KEY (original_id,uid,address_hash),
        KEY retry_id (retry_id),
        KEY archived (archived)
    ) ENGINE=MyISAM";
}

function HELLO_retryReady()
{
    static $ready = null;
    if ($ready === null) {
        $ready = (bool) DB_query(HELLO_retrySchema(), 1);
    }
    return $ready;
}

function HELLO_retryHash($email)
{
    return hash('sha256', trim($email));
}

function HELLO_isRetryKind($kind)
{
    return in_array($kind, array('retry_digest','retry_campaign'), true);
}

function HELLO_retryScope($kind)
{
    return in_array($kind, array('digest','retry_digest'), true) ? 'digest' : 'campaign';
}

function HELLO_retrySnapshot($row, $body)
{
    global $_TABLES;
    if (!HELLO_retryReady()) {
        return false;
    }
    $id = (int) $row['hello_id'];
    $uid = (int) $row['uid'];
    $hash = HELLO_retryHash($row['destinataire']);
    $from = DB_escapeString($row['expediteur']);
    $subject = DB_escapeString($row['subject']);
    $priority = (int) $row['priority'];
    $body = DB_escapeString($body);
    $now = time();
    // Snapshot before submission: a successful transport hand-off must not
    // remove the only recoverable body. Stats still gate eligibility.
    return (bool) DB_query("INSERT INTO {$_TABLES['hello_retry']}
        (original_id,uid,address_hash,sender,subject,priority,body,archived)
        VALUES ($id,$uid,'$hash','$from','$subject',$priority,'$body',$now)
        ON DUPLICATE KEY UPDATE sender=IF(retry_id=0,VALUES(sender),sender),
          subject=IF(retry_id=0,VALUES(subject),subject),
          priority=IF(retry_id=0,VALUES(priority),priority),
          body=IF(retry_id=0,VALUES(body),body), archived=IF(retry_id=0,VALUES(archived),archived)", 1);
}

function HELLO_retryPurge()
{
    global $_TABLES;
    $before = time() - 90 * 86400;
    return DB_query("UPDATE {$_TABLES['hello_retry']} SET body=NULL WHERE archived > 0 AND archived < $before AND body IS NOT NULL", 1);
}

/** Accept normalized reports and the standard Postfix single-recipient notice. */
function HELLO_retryParse($raw)
{
    $reports = array();
    $lines = preg_split('/\r\n|\n|\r/', $raw);
    foreach ($lines as $line) {
        $line = trim($line);
        if (preg_match('/^<?([^<>\s|:]+@[^<>\s|:]+)>?\s*\|\s*(.+)$/', $line, $m)
            || preg_match('/^<([^<>\s]+@[^<>\s]+)>:\s*(.+)$/', $line, $m)) {
            if (!filter_var($m[1], FILTER_VALIDATE_EMAIL)) {
                continue;
            }
            $diagnostic = $m[2];
            // Require a recognizable SMTP diagnostic, not a pasted address list.
            if (!preg_match('/\b[45]\d\d\b|\b[45]\.\d+\.\d+\b/i', $diagnostic)) {
                continue;
            }
            $email = strtolower($m[1]);
            $outcome = HELLO_classifyDelivery($diagnostic);
            // Conflicting reports must never override an invalid mailbox.
            if (!isset($reports[$email]) || $outcome === 'invalid') {
                $reports[$email] = $outcome;
            }
        }
    }
    return $reports;
}

function HELLO_retryImport($original, $raw)
{
    global $_TABLES;
    $original = (int) $original;
    $matched = 0;
    $unmatched = 0;
    foreach (HELLO_retryParse($raw) as $email => $outcome) {
        $safe = DB_escapeString($email);
        $hash = HELLO_retryHash($email);
        $res = DB_query("SELECT u.uid,u.email FROM {$_TABLES['users']} u
            INNER JOIN {$_TABLES['hello_stats']} s ON s.uid=u.uid
            WHERE s.hello_id=$original AND s.sent=1 AND LOWER(u.email)='$safe' AND u.uid>1", 1);
        if (!$res || DB_numRows($res) !== 1) {
            $unmatched++;
            continue;
        }
        $user = DB_fetchArray($res);
        $uid = (int) $user['uid'];
        $hash = HELLO_retryHash($user['email']);
        // A historical campaign may have matching stats but no recoverable body.
        if (!DB_query("INSERT INTO {$_TABLES['hello_retry']} (original_id,uid,address_hash,rejection)
            VALUES ($original,$uid,'$hash','$outcome') ON DUPLICATE KEY UPDATE
            rejection=IF(rejection='invalid',rejection,VALUES(rejection))", 1)) {
            $unmatched++;
            continue;
        }
        $fingerprint = hash('sha256', 'retry:' . $original . ':' . $uid . ':' . $hash . ':' . $outcome);
        HELLO_logDelivery(HELLO_deliveryDomain($email), $outcome, $original, $uid, $fingerprint);
        $matched++;
    }
    return array($matched,$unmatched);
}

/** Current subscription and address check; used again immediately before send. */
function HELLO_retryEligible($uid, $email, $scope)
{
    global $_TABLES;
    $uid = (int) $uid;
    if ($uid <= 1 || !filter_var($email,FILTER_VALIDATE_EMAIL)) {
        return false;
    }
    $safe = DB_escapeString($email);
    $scope = $scope === 'digest' ? 'digest' : 'campaign';
    $prefs = isset($_TABLES['user_attributes']) ? $_TABLES['user_attributes'] : $_TABLES['userprefs'];
    $res = DB_query("SELECT u.uid FROM {$_TABLES['users']} u INNER JOIN $prefs p ON p.uid=u.uid
        WHERE u.uid=$uid AND u.status=3 AND BINARY u.email=BINARY '$safe' AND p.emailfromadmin=1
        AND NOT EXISTS (SELECT 1 FROM {$_TABLES['hello_subscriptions']} s WHERE s.uid=u.uid AND s.scope='$scope' AND s.subscribed=0)", 1);
    return $res && DB_numRows($res) === 1;
}

function HELLO_retryCandidates($original, $scope)
{
    global $_TABLES;
    $original = (int) $original;
    $res = DB_query("SELECT r.uid,r.address_hash,r.rejection,r.retry_id,
        (r.body IS NOT NULL AND r.archived >= " . (time()-90*86400) . ") AS has_body,
        u.email FROM {$_TABLES['hello_retry']} r LEFT JOIN {$_TABLES['users']} u ON u.uid=r.uid
        WHERE r.original_id=$original AND r.rejection<>'' ORDER BY r.uid", 1);
    if (!$res) {
        throw new RuntimeException('Unable to read retry candidates');
    }
    $rows = array();
    while ($row = DB_fetchArray($res)) {
        $state = 'eligible';
        if ((int) $row['retry_id'] > 0) { $state = 'duplicate'; }
        elseif (!in_array($row['rejection'],array('spam','policy','temporary'),true)) { $state = 'unsafe'; }
        elseif (empty($row['has_body'])) { $state = 'missing'; }
        elseif (HELLO_domainSuspended((string) $row['email'])) { $state = 'suspended'; }
        elseif (HELLO_retryHash((string) $row['email']) !== $row['address_hash']
            || !HELLO_retryEligible($row['uid'], $row['email'], $scope)) { $state = 'unsubscribed'; }
        $row['state'] = $state;
        $rows[] = $row;
    }
    return $rows;
}

/** Only rebind Hello endpoints generated for this recipient and original ID. */
function HELLO_retryRebind($body,$original,$retry,$uid,$email,$scope)
{
    global $_CONF;
    $base = rtrim($_CONF['site_url'],'/') . '/hello/';
    $original = (int) $original;
    $retry = (int) $retry;
    $uid = (int) $uid;
    $hash = HELLO_unsubscribeHash($email,false);
    $found = false;
    foreach (array('&amp;', '&') as $amp) {
        $prefix = $base . 'unsubscribe.php?h=' . $hash . $amp . 'u=' . $uid . $amp . 'hid=';
        $suffix = $amp . 'scope=' . $scope;
        if (strpos($body,$prefix . $original . $suffix)!==false) { $found = true; }
        $body = str_replace($prefix . $original . $suffix,$prefix . $retry . $suffix,$body);
        $prefix = $base . 'track.php?h=';
        $suffix = $amp . 'u=' . $uid . '"';
        $body = str_replace($prefix . $original . $suffix,$prefix . $retry . $suffix,$body);
    }
    if (!$found) { throw new RuntimeException('Original unsubscribe link cannot be safely rebound'); }
    return $body;
}

function HELLO_retrySignature($rows)
{
    $keys = array();
    foreach ($rows as $row) {
        if ($row['state'] === 'eligible') { $keys[] = $row['uid'] . ':' . $row['address_hash']; }
    }
    sort($keys);
    return hash('sha256',implode('|',$keys));
}

function HELLO_retryCreate($original,$campaign,$expected,$signature)
{
    global $_TABLES;
    $original = (int) $original;
    $scope = HELLO_retryScope($campaign['kind']);
    $lockName = DB_escapeString('hello_retry_' . md5($_TABLES['hello_retry']));
    $lock = DB_query("SELECT GET_LOCK('$lockName',0) AS acquired",1);
    if (!$lock || (int) DB_fetchArray($lock)['acquired'] !== 1) {
        return 0;
    }
    $retry = 0;
    try {
        $rows = array_filter(HELLO_retryCandidates($original,$scope),function($row) { return $row['state']==='eligible'; });
        // The approved count must still be identical; no silently changed scope.
        if (!$rows || count($rows) !== (int) $expected || HELLO_retrySignature($rows) !== $signature) {
            return 0;
        }
        $subject = DB_escapeString($campaign['subject']);
        $creation = date('YmdHi');
        $kind = $scope==='digest' ? 'retry_digest' : 'retry_campaign';
        $label = 'Retry #' . $original;
        // Keep this campaign non-sendable until the complete queue is staged.
        if (!DB_query("INSERT INTO {$_TABLES['hello']} (subject,creation,email_group,quantity,status,kind,content)
            VALUES ('$subject','$creation','$label',0,3,'$kind','$label')",1)) {
            return 0;
        }
        $retry = (int) DB_insertId();
        if ($retry <= 0) { return 0; }
        foreach ($rows as $row) {
            if (HELLO_domainSuspended($row['email'])) { throw new RuntimeException('Retry domain suspended'); }
            $uid = (int) $row['uid'];
            $hash = $row['address_hash'];
            $res = DB_query("SELECT sender,subject,priority,body FROM {$_TABLES['hello_retry']}
                WHERE original_id=$original AND uid=$uid AND address_hash='$hash' AND retry_id=0 AND body IS NOT NULL",1);
            if (!$res || DB_numRows($res)!==1) { throw new RuntimeException('Retry archive changed'); }
            $saved=DB_fetchArray($res);
            $to=DB_escapeString($row['email']);
            $from=DB_escapeString($saved['sender']);
            $subject=DB_escapeString($saved['subject']);
            $body=DB_escapeString(HELLO_retryRebind($saved['body'],$original,$retry,$uid,$row['email'],$scope));
            $priority=(int) $saved['priority'];
            if (!DB_query("UPDATE {$_TABLES['hello_retry']} SET retry_id=$retry
                WHERE original_id=$original AND uid=$uid AND address_hash='$hash' AND retry_id=0",1)
                || !DB_query("INSERT INTO {$_TABLES['hello_queue']} (expediteur,destinataire,creation,hello_id,subject,content,priority,uid)
                VALUES ('$from','$to','$creation',$retry,'$subject','$body',$priority,$uid)",1)) {
                throw new RuntimeException('Unable to stage retry');
            }
        }
        $quantity=count($rows);
        if (!DB_query("UPDATE {$_TABLES['hello']} SET quantity=$quantity,status=0 WHERE hello_id=$retry AND status=3",1)) {
            throw new RuntimeException('Unable to activate retry');
        }
        return $retry;
    } catch (Exception $e) {
        if ($retry > 0) {
            DB_query("DELETE FROM {$_TABLES['hello_queue']} WHERE hello_id=$retry",1);
            DB_query("UPDATE {$_TABLES['hello_retry']} SET retry_id=0 WHERE retry_id=$retry",1);
        }
        COM_errorLog('Hello retry: ' . $e->getMessage());
        return 0;
    } finally {
        DB_query("SELECT RELEASE_LOCK('$lockName')",1);
    }
}
