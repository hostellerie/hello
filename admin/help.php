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

function display_documentation() {
    global $_CONF, $LANG_HELLO01;
	
    $display = '<div style="margin-top: 30px; margin-bottom: 30px;">';
    $display .= '<details open class="hello-details">';
    $display .= '<summary style="font-weight: bold; cursor: pointer; font-size: 1.1em;">' . $LANG_HELLO01['doc_title'] . '</summary>';
    
    $display .= '<div style="padding-top: 15px;">';
    $display .= '<p>' . $LANG_HELLO01['overview'] . '</p>';
    
    // Add usage instructions
    $display .= '<h3>' . $LANG_HELLO01['doc_send_title'] . '</h3>';
    $display .= $LANG_HELLO01['doc_send_body'];
    
    $display .= '<h3>' . $LANG_HELLO01['doc_crm_title'] . '</h3>';
    $display .= $LANG_HELLO01['doc_crm_body'];
    
    $display .= '<h3>' . $LANG_HELLO01['doc_config_title'] . '</h3>';
    $display .= $LANG_HELLO01['doc_config_body'];
    
    $display .= '<h3>' . $LANG_HELLO01['doc_mdigest_title'] . '</h3>';
    $display .= $LANG_HELLO01['doc_mdigest_body'];
    
    $display .= '</div>';
    $display .= '</details>';
    $display .= '</div>';
	
	return $display;
}

$display .= hello_admin_menu($LANG_HELLO01['doc_title'], '');
$display .= '<div class="hello-workspace">' . display_documentation() . '</div>';
$display .= COM_endBlock(COM_getBlockTemplate('_admin_block', 'footer'));
COM_output(HELLO_adminDocument($display));
?>
