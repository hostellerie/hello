<?php

/**
* @package hello
*/
/* Reminder: always indent with 4 spaces (no tabs). */
// +---------------------------------------------------------------------------+
// | hello Plugin 2.3.0                                                        |
// +---------------------------------------------------------------------------+
// | index.php                                                                 |
// |                                                                           |
// | Geeklog hello administration page                                         |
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

// Accept an already-open digest form from before the workspace split.
if (isset($_SERVER['REQUEST_METHOD']) && $_SERVER['REQUEST_METHOD'] === 'POST'
    && (isset($_POST['refreshdigest']) || isset($_POST['previewit'])
        || isset($_POST['testit']) || isset($_POST['sendit']))) {
    require __DIR__ . '/digest.php';
    return;
}
require_once '../../../lib-common.php';
require_once '../../auth.inc.php';


$display = '';

if (!SEC_hasRights ('hello.edit')) {
    $display .= COM_startBlock ($MESSAGE[30], '',
                                COM_getBlockTemplate ('_msg_block', 'header'));
    $display .= $MESSAGE[36];
    $display .= COM_endBlock (COM_getBlockTemplate ('_msg_block', 'footer'));
    $display = COM_createHTMLDocument($display);
    
    COM_accessLog ("User {$_USER['username']} tried to illegally access the hello administration screen.");
    
    COM_output($display);
    exit;
}

function HELLO_getGlobalStats() {
    global $_TABLES, $LANG_HELLO01;
    
    $rejected = HELLO_deliveryReady() ? (int) DB_getItem($_TABLES['hello_delivery'], 'COUNT(*)', "outcome IN ('spam','policy','invalid','temporary','unknown')") : null;
    $total_campaigns = (int) DB_getItem($_TABLES['hello'], 'COUNT(*)');
    $total_sent = (int) DB_getItem($_TABLES['hello_stats'], 'COUNT(*)', "sent = 1");
    $total_opens = (int) DB_getItem($_TABLES['hello_stats'], 'COUNT(*)', "opened >= 1");
    
    // Pour les clics, on compte le nombre d'utilisateurs uniques ayant cliquÃ©
    $result_clicks = DB_query("SELECT COUNT(DISTINCT uid) AS unique_clicks FROM {$_TABLES['hello_urls_clicked']}");
    $row_clicks = DB_fetchArray($result_clicks);
    $total_clicks = (int) $row_clicks['unique_clicks'];
    
    $open_rate = ($total_sent > 0) ? round(($total_opens / $total_sent) * 100) : 0;
    if ($open_rate > 100) $open_rate = 100; // Cap at 100% just in case
    
    $click_rate = ($total_sent > 0) ? round(($total_clicks / $total_sent) * 100) : 0;
    if ($click_rate > 100) $click_rate = 100; // Cap at 100% just in case
    
    // Membres
    $total_members = (int) DB_getItem($_TABLES['users'], 'COUNT(*)', "uid > 1 AND status = 3");
    
    $emailfromadmin_field = isset($_TABLES['user_attributes']) ? 'ua.emailfromadmin' : 'up.emailfromadmin';
    $prefs_table = isset($_TABLES['user_attributes']) ? $_TABLES['user_attributes'] . ' ua' : $_TABLES['userprefs'] . ' up';
    $prefs_join = isset($_TABLES['user_attributes']) ? 'u.uid = ua.uid' : 'u.uid = up.uid';
    
    $result_subscribed = DB_query("SELECT COUNT(*) AS count FROM {$_TABLES['users']} u LEFT JOIN $prefs_table ON $prefs_join WHERE u.uid > 1 AND u.status = 3 AND u.email != '' AND $emailfromadmin_field = 1");
    $row_subscribed = DB_fetchArray($result_subscribed);
    $total_subscribed = (int) $row_subscribed['count'];
    
    $subscribed_rate = ($total_members > 0) ? round(($total_subscribed / $total_members) * 100) : 0;
    
    // Top 5 Domains
    $result_domains = DB_query("SELECT SUBSTRING_INDEX(u.email, '@', -1) AS domain, COUNT(*) AS count FROM {$_TABLES['users']} u LEFT JOIN $prefs_table ON $prefs_join WHERE u.uid > 1 AND u.status = 3 AND u.email != '' AND $emailfromadmin_field = 1 GROUP BY domain ORDER BY count DESC LIMIT 5");
    $top_domains_html = '<div style="text-align:left; font-size:14px; margin-top:10px;">';
    while ($row_domain = DB_fetchArray($result_domains)) {
        $dom_count = (int)$row_domain['count'];
        $dom_pct = ($total_subscribed > 0) ? round(($dom_count / $total_subscribed) * 100) : 0;
        $top_domains_html .= '<div style="margin-bottom:4px;"><strong>' . htmlspecialchars($row_domain['domain']) . '</strong> ' . $dom_count . ' <span style="color:#7f8c8d; font-size:12px;">(' . $dom_pct . '%)</span></div>';
    }
    $top_domains_html .= '</div>';
    
    // Queue Status
    $queue_remaining = (int) DB_getItem($_TABLES['hello_queue'], 'COUNT(*)');
    $queue_html = '';
    
    if ($queue_remaining == 0) {
        $queue_html = '<div style="margin-top:10px; padding:10px; background:#e8f8f5; border-left:4px solid #1abc9c; color:#16a085; font-size:14px; font-weight:bold;">' . $LANG_HELLO01['queue_empty'] . '</div>';
    } else {
        $result_q = DB_query("SELECT SUM(h.quantity) AS total_quantity FROM {$_TABLES['hello']} h WHERE h.hello_id IN (SELECT DISTINCT hello_id FROM {$_TABLES['hello_queue']})");
        $row_q = DB_fetchArray($result_q);
        $total_planned = (int) $row_q['total_quantity'];
        
        if ($total_planned < $queue_remaining) $total_planned = $queue_remaining; 
        
        $total_sent_in_queue = $total_planned - $queue_remaining;
        $queue_pct = ($total_planned > 0) ? round(($total_sent_in_queue / $total_planned) * 100) : 0;
        
        $queue_html = '<div style="margin-top:10px;">';
        $queue_html .= '<div style="display:flex; justify-content:space-between; font-size:13px; color:#34495e; margin-bottom:5px;"><span><strong>' . $queue_remaining . '</strong> ' . $LANG_HELLO01['queue_remaining'] . '</span><span>' . $queue_pct . $LANG_HELLO01['queue_sent_pct'] . '</span></div>';
        $queue_html .= '<div style="width:100%; background-color:#e0e0e0; border-radius:10px; overflow:hidden; height:14px;">';
        $queue_html .= '<div style="width:' . $queue_pct . '%; background-color:#3498db; height:100%; transition:width 0.5s;"></div>';
        $queue_html .= '</div>';
        $queue_html .= '</div>';
    }
    
    // Top 5 Readers
    $result_readers = DB_query("SELECT u.username, SUM(s.opened) as score FROM {$_TABLES['hello_stats']} s INNER JOIN {$_TABLES['users']} u ON s.uid = u.uid WHERE s.opened > 0 GROUP BY s.uid ORDER BY score DESC LIMIT 5");
    $top_readers_html = '<div style="text-align:left; font-size:14px; margin-top:10px;">';
    while ($row_reader = DB_fetchArray($result_readers)) {
        $top_readers_html .= '<div style="margin-bottom:4px;"><strong>' . htmlspecialchars($row_reader['username']) . '</strong> <span style="color:#7f8c8d; font-size:12px;">(' . (int)$row_reader['score'] . ' ' . $LANG_HELLO01['top_opens'] . ')</span></div>';
    }
    if (DB_numRows($result_readers) == 0) {
        $top_readers_html .= '<div style="color:#7f8c8d; font-size:13px;">' . $LANG_HELLO01['top_no_data'] . '</div>';
    }
    $top_readers_html .= '</div>';
    
    $html = '<div class="hello-metrics">';
    $metrics = array(
        array($total_campaigns, 'stat_campaigns'),
        array(number_format($total_sent, 0, ',', ' '), 'delivery_accepted'),
        array($rejected === null ? '—' : $rejected, 'delivery_reported'),
        array($open_rate . '%', 'stat_open_rate'),
        array($click_rate . '%', 'stat_click_rate')
    );
    foreach ($metrics as $metric) {
        $html .= '<div class="hello-metric"><strong>' . $metric[0] . '</strong><span>' . $LANG_HELLO01[$metric[1]] . '</span></div>';
    }
    $html .= '</div><p><strong>' . $LANG_HELLO01['stat_subscribed'] . '</strong> '
        . $total_subscribed . ' / ' . $total_members . ' (' . $subscribed_rate . '%)</p>';
    $html .= '<p>' . $LANG_HELLO01['delivery_explain'] . '</p>';
    $html .= '<section class="hello-panel"><h3>' . $LANG_HELLO01['queue_status'] . '</h3>' . $queue_html . '</section>';
    $html .= '<details class="hello-details"><summary>' . $LANG_HELLO01['dashboard_details'] . '</summary>'
        . '<h3>' . $LANG_HELLO01['top_readers'] . '</h3>' . $top_readers_html
        . '<h3>' . $LANG_HELLO01['top_domains'] . '</h3>' . $top_domains_html . '</details>';
    return $html;
}

$display .= hello_admin_menu($LANG_HELLO01['dashboard_title'], $LANG_HELLO01['inst_index']);
$display .= '<div class="hello-workspace">' . HELLO_getGlobalStats();
$display .= '<h3>' . $LANG_HELLO01['quick_actions'] . '</h3><div class="hello-actions">';
$base = $_CONF['site_admin_url'] . '/plugins/hello/';
if (SEC_hasRights('user.mail')) {
    $display .= '<a class="hello-action" href="' . $base . 'digest.php">' . $LANG_HELLO01['digest_page_title'] . '</a>';
}
$display .= '<a class="hello-action" href="' . $base . 'email_group.php">' . $LANG_HELLO01['send_email_group'] . '</a>';
$display .= '<a class="hello-action" href="' . $base . 'subscribers.php">' . $LANG_HELLO01['crm_dashboard'] . '</a>';
if (SEC_hasRights('user.edit')) {
    $display .= '<a class="hello-action" href="' . $base . 'search.php">' . $LANG_HELLO01['member_search'] . '</a>';
}
$display .= '</div></div>';
$display .= COM_endBlock(COM_getBlockTemplate('_admin_block', 'footer'));
COM_output(HELLO_adminDocument($display));
?>
