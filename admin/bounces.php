<?php

/* Reminder: always indent with 4 spaces (no tabs). */
// +---------------------------------------------------------------------------+
// | hello Plugin 2.3.0                                                        |
// +---------------------------------------------------------------------------+
// | bounces.php
// |                                                                           |
// | Geeklog hello plugin file                                                 |
// +---------------------------------------------------------------------------+

require_once '../../../lib-common.php';
require_once '../../auth.inc.php';

if (!SEC_hasRights('hello.edit')) {
    $display = COM_startBlock($MESSAGE[30], '', COM_getBlockTemplate('_msg_block', 'header'));
    $display .= $MESSAGE[36];
    $display .= COM_endBlock(COM_getBlockTemplate('_msg_block', 'footer'));
    COM_accessLog("User {$_USER['username']} tried to illegally access the hello bounces screen.");
    COM_output(COM_createHTMLDocument($display));
    exit;
}

require_once $_CONF['path_system'] . 'lib-admin.php';

$display = '';
$ready = HELLO_deliveryReady();
$policy = HELLO_deliveryPolicy();
$esc = function ($v) { return htmlspecialchars((string) $v, ENT_QUOTES, 'UTF-8'); };
if ($ready && (isset($_POST['save_delivery']) || isset($_POST['report_delivery'])) && SEC_checkToken()) {
    if (isset($_POST['save_delivery'])) {
        $bounds = array('limit' => 10000, 'threshold' => 1000, 'pause' => 10080);
        $values = array();
        foreach ($bounds as $key => $max) {
            $raw = isset($_POST[$key]) ? $_POST[$key] : '';
            if (!is_string($raw) || !ctype_digit($raw) || (int) $raw > $max) {
                $values = array();
                break;
            }
            $values[$key] = (int) $raw * ($key === 'pause' ? 60 : 1);
        }
        if (count($values) === 3) {
            foreach ($values as $key => $value) {
                DB_query("REPLACE INTO {$_TABLES['vars']} (name,value) VALUES ('hello_delivery_$key','$value')");
            }
            $policy = HELLO_deliveryPolicy();
            $display .= COM_showMessageText($LANG_HELLO01['delivery_saved'], 'success');
        } else {
            $display .= COM_showMessageText($LANG_HELLO01['delivery_invalid_policy'], 'warning');
        }
    } else {
        $raw = isset($_POST['delivery_reports']) && is_string($_POST['delivery_reports']) ? $_POST['delivery_reports'] : '';
        $reference = isset($_POST['delivery_reference']) && is_string($_POST['delivery_reference']) ? trim($_POST['delivery_reference']) : '';
        $processed = 0;
        $skipped = 0;
        if ($reference !== '' && strlen($reference) <= 100 && strlen($raw) <= 100000) {
            foreach (preg_split('/\r?\n/', $raw) as $line) {
                if (trim($line) === '') { continue; }
                $parts = explode('|', $line, 2);
                $email = trim($parts[0]);
                $diagnostic = isset($parts[1]) ? trim($parts[1]) : '';
                if (!filter_var($email, FILTER_VALIDATE_EMAIL) || $diagnostic === '') { $skipped++; continue; }
                $fingerprint = hash('sha256', $reference . '|' . strtolower($email) . '|' . $diagnostic);
                if (HELLO_logDelivery(HELLO_deliveryDomain($email), HELLO_classifyDelivery($diagnostic), 0, 0, $fingerprint)) {
                    $processed++;
                } else {
                    $skipped++;
                }
            }
            $display .= COM_showMessageText(sprintf($LANG_HELLO01['delivery_import_result'], $processed, $skipped), 'success');
        } else {
            $display .= COM_showMessageText($LANG_HELLO01['delivery_invalid_report'], 'warning');
        }
    }
}



if (isset($_POST['process_bounces']) && isset($_POST['confirm_invalid']) && SEC_checkToken()) {
    $emails_raw = isset($_POST['bounced_emails']) ? $_POST['bounced_emails'] : '';
    
    // Normalize separators (commas, semicolons, newlines) to spaces, then split
    $emails_raw = str_replace(array(',', ';', "\r\n", "\n", "\r"), ' ', $emails_raw);
    $email_list = explode(' ', $emails_raw);
    
    $processed = 0;
    $not_found = 0;
    
    $table_pref = isset($_TABLES['user_attributes']) ? $_TABLES['user_attributes'] : $_TABLES['userprefs'];
    
    foreach ($email_list as $email) {
        $email = trim($email);
        if (!empty($email) && filter_var($email, FILTER_VALIDATE_EMAIL)) {
            $email_sql = DB_escapeString($email);
            
            // Find user id by email
            $uid_query = DB_query("SELECT uid FROM {$_TABLES['users']} WHERE email = '$email_sql'");
            
            if (DB_numRows($uid_query) > 0) {
                while ($row = DB_fetchArray($uid_query)) {
                    $uid = (int) $row['uid'];
                    DB_query("UPDATE $table_pref SET emailfromadmin = 0 WHERE uid = $uid");
                    HELLO_setSubscription($uid, 'campaign', false, 'bounce', 0, 'hard bounce');
                    HELLO_setSubscription($uid, 'digest', false, 'bounce', 0, 'hard bounce');
                    $processed++;
                }
            } else {
                $not_found++;
            }
        }
    }
    
    if ($processed > 0) {
        $display .= COM_showMessageText(sprintf($LANG_HELLO01['bounces_success'], $processed), 'success');
    }
    if ($not_found > 0) {
        $display .= COM_showMessageText(sprintf($LANG_HELLO01['bounces_warning'], $not_found), 'warning');
    }
    if ($processed == 0 && $not_found == 0) {
        $display .= COM_showMessageText($LANG_HELLO01['bounces_empty'], 'warning');
    }
}

$display = hello_admin_menu($LANG_HELLO01['bounces_title'], $LANG_HELLO01['bounces_desc']) . $display;
if ($ready) {
    $display .= '<h3>' . $LANG_HELLO01['delivery_title'] . '</h3><p>' . $LANG_HELLO01['delivery_explain'] . '</p>';
    $state = HELLO_deliveryState($policy);
    $res = DB_query("SELECT domain,
        SUM(outcome='accepted') AS accepted, SUM(outcome='submit_failed') AS failed,
        SUM(outcome IN ('spam','policy','invalid','temporary','unknown')) AS reported,
        SUM(outcome='spam') AS spam, SUM(outcome='policy') AS policy,
        SUM(outcome='invalid') AS invalid, SUM(outcome='temporary') AS temporary,
        SUM(outcome='unknown') AS unknown
        FROM {$_TABLES['hello_delivery']} GROUP BY domain ORDER BY accepted DESC, domain", 1);
    $display .= '<div style="overflow:auto"><table class="admin-list-table"><thead><tr>';
    foreach (array('delivery_domain','delivery_accepted','delivery_failed','delivery_reported','delivery_spam','delivery_policy','delivery_invalid','delivery_temporary','delivery_unknown','delivery_state') as $key) {
        $display .= '<th>' . $LANG_HELLO01[$key] . '</th>';
    }
    $display .= '</tr></thead><tbody>';
    if ($res) {
        while ($row = DB_fetchArray($res)) {
            $display .= '<tr><td>' . $esc($row['domain']) . '</td>';
            foreach (array('accepted','failed','reported','spam','policy','invalid','temporary','unknown') as $key) {
                $display .= '<td>' . (int) $row[$key] . '</td>';
            }
            $blocked = is_array($state) && isset($state[$row['domain']]) && HELLO_domainBlocked($state[$row['domain']], $policy);
            $display .= '<td>' . $LANG_HELLO01[$blocked ? 'delivery_paused' : 'delivery_active'] . '</td></tr>';
        }
    }
    $display .= '</tbody></table></div><p>' . $LANG_HELLO01['delivery_diagnostic'] . '</p>';
    $token = '<input type="hidden" name="' . CSRF_TOKEN . '" value="' . SEC_createToken() . '" />';
    $display .= '<h3>' . $LANG_HELLO01['delivery_settings'] . '</h3><form method="post">' . $token;
    foreach (array('limit','threshold','pause') as $key) {
        $display .= '<p><label>' . $LANG_HELLO01['delivery_' . $key] . ' <input type="number" min="0" name="' . $key . '" value="' . ($key === 'pause' ? (int) ($policy[$key]/60) : $policy[$key]) . '" /></label></p>';
    }
    $display .= '<button name="save_delivery" value="1">' . $LANG_HELLO01['delivery_save'] . '</button></form>';
    $display .= '<h3>' . $LANG_HELLO01['delivery_import'] . '</h3><p>' . $LANG_HELLO01['delivery_import_help'] . '</p>';
    $display .= '<form method="post">' . $token . '<p><label>' . $LANG_HELLO01['delivery_reference'] . ' <input name="delivery_reference" maxlength="100" /></label></p>';
    $display .= '<textarea name="delivery_reports" rows="6" style="width:100%" placeholder="person@example.org | 550 spam detected"></textarea>';
    $display .= '<p><button name="report_delivery" value="1">' . $LANG_HELLO01['delivery_import'] . '</button></p></form>';
} else {
    $display .= COM_showMessageText($LANG_HELLO01['delivery_unavailable'], 'warning');
}

$display .= '<div style="background:#f9f9f9; padding: 20px; border:1px solid #ddd; border-radius:4px; margin-top:20px;">';
$display .= '<h3>' . $LANG_HELLO01['bounces_import_title'] . '</h3>';
$display .= '<p>' . $LANG_HELLO01['bounces_import_desc'] . '</p>';

$display .= '<form action="' . $_CONF['site_admin_url'] . '/plugins/hello/bounces.php" method="POST">';
$display .= '<textarea name="bounced_emails" style="width: 100%; height: 200px; padding: 10px; font-family: monospace;" placeholder="jean.dupont@example.com, marie@test.fr..."></textarea>';
$display .= '<br/><br/>';
$display .= '<input type="hidden" name="' . CSRF_TOKEN . '" value="' . SEC_createToken() . '">';
$display .= '<p><label><input type="checkbox" name="confirm_invalid" value="1" required /> ' . $LANG_HELLO01['delivery_confirm_invalid'] . '</label></p>';
$display .= '<input type="submit" name="process_bounces" value="' . $LANG_HELLO01['bounces_btn'] . '" class="uk-button uk-button-danger" style="padding: 10px 20px; background: #dc3545; color: white; border: none; cursor: pointer; border-radius: 3px;">';
$display .= '</form>';
$display .= '</div>';

$display .= COM_endBlock(COM_getBlockTemplate('_admin_block', 'footer'));
$display = HELLO_adminDocument($display);
COM_output($display);

?>