<?php

/**
* @package hello
*/
/* Reminder: always indent with 4 spaces (no tabs). */
// +---------------------------------------------------------------------------+
// | hello Plugin 2.2.1                                                        |
// +---------------------------------------------------------------------------+
// | manual.php                                                                |
// +---------------------------------------------------------------------------+
// | Copyright (C) 2016-2026 by the following authors:                         |
// |                                                                           |
// | Authors: ::Ben - ben AT geeklog DOT fr                                    |
// +---------------------------------------------------------------------------+
// |                                                                           |
// | This program is free software; you can redistribute it and/or             |
// | modify it under the terms of the GNU General Public License               |
// | as published by the Free Software Foundation; either version 2            |
// | of the License, or (at your option) any later version.                    |
// |                                                                           |
// | This program is distributed in the hope that it will be useful,           |
// | but WITHOUT ANY WARRANTY; without even the implied warranty of            |
// | MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the             |
// | GNU General Public License for more details.                              |
// |                                                                           |
// | You should have received a copy of the GNU General Public License         |
// | along with this program; if not, write to the Free Software Foundation,   |
// | Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.           |
// |                                                                           |
// +---------------------------------------------------------------------------+
//

require_once '../../../lib-common.php';
require_once '../../auth.inc.php';

$display = '';

if (!SEC_hasRights ('hello.edit')) {

    $display .= COM_startBlock ($MESSAGE[30], '',
                                COM_getBlockTemplate ('_msg_block', 'header'));
    $display .= $MESSAGE[36];
    $display .= COM_endBlock (COM_getBlockTemplate ('_msg_block', 'footer'));

    COM_accessLog ("User {$_USER['username']} tried to illegally access the hello administration screen.");
    
    $display = COM_createHTMLDocument($display);
    COM_output($display);
    exit;
}

function HELLO_count_hello () {

    global $_CONF, $_TABLES, $_USER, $LANG_HELLO01, $_HE_CONF;
	
    $heure_script = date('YmdHi', time());
    $sql = "SELECT COUNT(*) FROM {$_TABLES['hello_queue']} q "
         . "INNER JOIN {$_TABLES['hello']} h ON q.hello_id = h.hello_id "
         . "WHERE q.creation <= " . $heure_script . " AND h.status = 0";
    $domains = HELLO_suspendedDomains();
    if ($domains === false) { $sql .= ' AND 1=0'; }
    elseif ($domains) {
        $quoted = array_map(function ($domain) { return "'" . DB_escapeString($domain) . "'"; }, $domains);
        $sql .= " AND LOWER(TRIM(SUBSTRING_INDEX(q.destinataire, '@', -1))) NOT IN (" . implode(',', $quoted) . ")";
    }
    $result = DB_query($sql);
    $row = DB_fetchArray($result);
    $hellos = (int) $row[0];
    
    $total_queue = (int) DB_count($_TABLES['hello_queue'], '1', '1');
    $paused_or_future = $total_queue - $hellos;
    
    $retval = HELLO_domainWarning() . '<p>' . $LANG_HELLO01['manual_intro'] . '</p>';
    $retval .= '<p><strong>' . $hellos . ' ' . $LANG_HELLO01['email_schedule'] . '</strong> ' . $LANG_HELLO01['ready_to_send'] . '</p>';
    
    if ($paused_or_future > 0) {
        $retval .= '<p><small><em>' . sprintf($LANG_HELLO01['manual_paused_note'], $paused_or_future) . '</em></small></p>';
    }
    
    $preparing = (int) DB_getItem($_TABLES['hello'], 'COUNT(*)', "kind='digest' AND status=2");
    if ($preparing > 0) {
        $retval .= '<p><strong>' . $LANG_HELLO01['digest_preparing'] . '</strong></p>';
        $retval .= '<form method="post" action="' . $_CONF['site_admin_url'] . '/plugins/hello/manual.php">'
            . '<input type="hidden" name="' . CSRF_TOKEN . '" value="' . SEC_createToken() . '">'
            . '<button type="submit" name="action" value="prepare">' . $LANG_HELLO01['digest_prepare_next'] . '</button></form>';
    }
    if ($hellos > 0) {
        $token = SEC_createToken();
        $retval .= '<form action="' . $_CONF['site_admin_url'] . '/plugins/hello/manual.php" method="post">';
        $retval .= '<input type="hidden" name="action" value="go">';
        $retval .= '<input type="hidden" name="' . CSRF_TOKEN . '" value="' . $token . '">';
        $retval .= '<button type="submit">' . $LANG_HELLO01['send_next'] . '</button> ';
        $retval .= $_HE_CONF['max_email'] . ' ' . $LANG_HELLO01['max'];
        $retval .= '</form>';
    }  
    
    return $retval;
}

function HELLO_queue_maintenance()
{
    global $_CONF, $LANG_HELLO01;

    $cron_command = '*/2 * * * * /usr/bin/php '
        . $_CONF['path'] . 'plugins/hello/cron.php '
        . $_SERVER['HTTP_HOST'] . ' > /dev/null 2>&1';

    $retval = '<hr style="margin:30px 0;">';
    $retval .= '<h3>' . $LANG_HELLO01['doc_ddigest_title'] . '</h3>';
    $retval .= $LANG_HELLO01['doc_ddigest_body'];
    $retval .= '<h4>' . $LANG_HELLO01['cron_title'] . '</h4>';
    $retval .= '<p>' . $LANG_HELLO01['cron_desc'] . '</p>';
    $retval .= '<pre style="background:#fff; padding:10px; border:1px solid #ccc; overflow-x:auto;">'
        . htmlspecialchars($cron_command, ENT_QUOTES, 'UTF-8')
        . '</pre>';

    return $retval;
}

// MAIN
$action = isset($_POST['action']) ? $_POST['action'] : '';

// Process the requested batch before building the navigation so its count
// reflects the remaining queue, not the count before the send.
$body = '';
if ($action === 'prepare') {
    if (SEC_checkToken()) {
        HELLO_prepareDigestQueue();
    } else {
        $body .= COM_showMessageText($MESSAGE[37], $MESSAGE[30]);
    }
    $body .= HELLO_count_hello();
    $body .= HELLO_queue_maintenance();
} elseif ($action === 'go') {
    if (SEC_checkToken()) {
        $body .= HELLO_send_hello(true);
    } else {
        $body .= COM_showMessageText($MESSAGE[37], $MESSAGE[30]);
    }
} else {
    $body .= HELLO_count_hello();
    $body .= HELLO_queue_maintenance();
}

$display .= hello_admin_menu($LANG_HELLO01['manual'], $LANG_HELLO01['inst_manual']);
$display .= $body;

$display .= COM_endBlock(COM_getBlockTemplate('_admin_block', 'footer'));
$display = HELLO_adminDocument($display);
COM_output($display);

?>