<?php

/* Reminder: always indent with 4 spaces (no tabs). */
// +---------------------------------------------------------------------------+
// | hello Plugin 2.3.0                                                        |
// +---------------------------------------------------------------------------+
// | functions.inc                                                             |
// |                                                                           |
// | This file does two things: 1) it implements the necessary Geeklog Plugin  |
// | API method and 2) implements all the common code needed by the hello      |
// | plugin' PHP files.                                                        |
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

if (strpos(strtolower($_SERVER['PHP_SELF']), 'functions.inc') !== false) {
    die('This file can not be used on its own.');
}

global $_CONF, $_TABLES, $_DB_table_prefix;

$pi_name    = 'hello';

// database table names 
$_TABLES['hello']               = $_DB_table_prefix . 'hello';
$_TABLES['hello_queue']    = $_DB_table_prefix . 'hello_queue';
$_TABLES['hello_delivery'] = $_DB_table_prefix . 'hello_delivery';
$_TABLES['hello_retry'] = $_DB_table_prefix . 'hello_retry';
$_TABLES['hello_stats']    = $_DB_table_prefix . 'hello_stats';
$_TABLES['hello_urls_clicked'] = $_DB_table_prefix . 'hello_urls_clicked';
$_TABLES['hello_links'] = $_DB_table_prefix . 'hello_links';
$_TABLES['hello_subscriptions'] = $_DB_table_prefix . 'hello_subscriptions';
$_TABLES['hello_subscription_events'] = $_DB_table_prefix . 'hello_subscription_events';
	
// path to the plugin
$plugin_path = $_CONF['path'] . 'plugins/hello/';

// Set lang file or english by default
$langfile = $plugin_path . 'language/' . $_CONF['language'] . '.php';

if (file_exists($langfile)) {
    require_once $langfile;
} else {
    require_once $plugin_path . 'language/english.php';
}


// Check and see if we need to load the plugin configuration. HE and he refert to hello plugin
 
if (!isset($_HE_CONF['max_email'])) {
    require_once $_CONF['path_system'] . 'classes/config.class.php';
    
    $he_config = config::get_instance();
    $_HE_CONF = $he_config->get_config('hello');
}


// +---------------------------------------------------------------------------+
// | Geeklog Plugin API Implementations                                        |
// +---------------------------------------------------------------------------+


// Returns the administrative option for this plugin
// Adds the plugin to the Admin menu
// @return   array   Array containing (plugin name, plugin admin url, # of items in plugin or '')

function plugin_getadminoption_hello() {
    
    global $_CONF, $LANG_HELLO01, $_TABLES, $_SCRIPTS;
    
	$blink = '';
	$alert = '';
	
    if (SEC_hasRights('hello.edit')) {
        if (SEC_hasRights('user.mail')) {
			if ($_CONF['emailstories'] == 1) {
				$lastrun = DB_getItem ($_TABLES['vars'], 'value', "name = 'lastemailedstories'");
				if ($lastrun == '') $lastrun = 0;
				$storysql = "SELECT sid FROM {$_TABLES['stories']} WHERE draft_flag = 0 AND date <= NOW() AND date >= '{$lastrun}'";
				$result = DB_query ($storysql);
				$count = DB_numRows ($result);
			} else {
				$count = 0;
			}

			if ($count > 0) {
				
				$alert = ' <strong><span style="color:red">' . $count . '</span></strong>';
			}
		}
		
		return array($LANG_HELLO01['plugin_name'] . $alert, $_CONF['site_admin_url'] . '/plugins/hello/index.php');
    } else {
       return;
    }
}

function plugin_commentsupport_hello()
{
    // hello will use comments
    return false;
}

// This will put an option for hello in the command and control block on
// moderation.php

function plugin_cclabel_hello()
{
    global $_CONF, $LANG_HELLO01;

    if (SEC_hasRights ('hello.edit')) {
        return array ($LANG_HELLO01['plugin_name'],
                $_CONF['site_admin_url'] . '/plugins/hello/index.php',
                plugin_geticon_hello ());
    }

    return false;
}


// Returns the URL of the plugin's icon
// @return   string      URL of the icon

function plugin_geticon_hello ()
{
    global $_CONF;
    return $_CONF['site_admin_url']  .'/plugins/hello/images/hello.png';
}

// Return the current version of code.
// Used in the Plugin Editor to show the registered version and code version


function plugin_chkVersion_hello()
{
    global $_CONF;

    require_once $_CONF['path'] . 'plugins/hello/autoinstall.php';

    $inst_parms = plugin_autoinstall_hello('hello');

    return $inst_parms['info']['pi_version'];
}

// Automatic uninstall function for plugins
// @return   array
// This code is automatically uninstalling the plugin.
// It passes an array to the core code function that removes
// tables, groups, features and php blocks from the tables.
// Additionally, this code can perform special actions that cannot be
// foreseen by the core code (interactions with other plugins for example)

function plugin_autouninstall_hello ()
{
    $out = array (
        /* give the name of the tables, without $_TABLES[] */
        'tables' => array('hello', 'hello_queue', 'hello_stats', 'hello_urls_clicked', 'hello_links', 'hello_subscriptions', 'hello_subscription_events', 'hello_delivery', 'hello_retry'),
        /* give the full name of the group, as in the db */
        'groups' => array('hello Admin'),
        /* give the full name of the feature, as in the db */
        'features' => array('hello.edit'),
        /* give the full name of the block, including 'phpblock_', etc */
        'php_blocks' => array(),
        /* give all vars with their name */
        'vars'=> array('hello_hourly_count', 'hello_hourly_reset', 'hello_last_cron', 'hello_last_digest_sent', 'hello_digest_done')
    );

    return $out;
}


// Get path for the template files.
//* @param    string  $path   subdirectory within the base template path
// @return   string          full path to template directory

function hello_templatePath ($path = '')
{
    global $_CONF;

    if (empty ($path)) {
        $layout_path = $_CONF['path_layout'] . $pi_name;
    } else {
        $layout_path = $_CONF['path_layout'] . $pi_name .  '/' . $path;
    }

    if (is_dir ($layout_path)) {
        $retval = $layout_path;
    } else {
        $retval = $_CONF['path'] . 'plugins/' . $pi_name . '/templates';
        if (!empty ($path)) {
            $retval .= '/' . $path;
        }
    }

    	return $retval;
}

// Update the hello plugin

function plugin_upgrade_hello()
{
    global $_CONF, $_TABLES, $_DB_table_prefix, $_DB_dbms;

    $installed_version = DB_getItem($_TABLES['plugins'], 'pi_version',
                                    "pi_name = 'hello'");
    
    $code_version = plugin_chkVersion_hello();
    
    if ($installed_version == $code_version) {
        return true;
    }

    require_once $_CONF['path'] . 'plugins/hello/autoinstall.php';
    require_once $_CONF['path'] . 'plugins/hello/install_defaults.php';
    require_once $_CONF['path_system'] . 'classes/config.class.php';

    if (! plugin_compatible_with_this_version_hello('hello')) {
        return 3002;
    }

    $update_file = $_CONF['path'] . 'plugins/hello/sql/' . $_DB_dbms . '_updates.php';
    if (file_exists($update_file)) {
        require_once $update_file;
    }
    
    $install_updates_file = $_CONF['path'] . 'plugins/hello/install_updates.php';
    if (file_exists($install_updates_file)) {
        require_once $install_updates_file;
    }

    $current_version = $installed_version;
    $done = false;
    $current_config = false;
    
    while (! $done) {
        switch( $current_version ) {
            
            case '1.0.0':
                //rename db hello_file_envoi
                DB_query("RENAME TABLE $_DB_table_prefix"."hello_file_envoi TO {$_TABLES['hello_queue']};");
                
                //upgrade config values
                $c = config::get_instance();
                $c->del('site_name', 'classifieds');
                $c->del('hellologinrequired', 'hello');
                $c->del('hidehellomenu', 'hello');
                $c->del('showleftblocks1', 'hello');
                $c->del('showrightblocks1', 'hello');	
                $c->del('showleftblocks2', 'hello');
                $c->del('showrightblocks2', 'hello');
                
                $c->add('max_email', $_HE_DEFAULT['max_email'],
                    'text', 0, 0, 0, 10, true, 'hello');
                    
                $current_version = '2.0';
                break;
                
            case '2.0':
                $current_version = '2.1';
                break;
                
            case '2.1':
                $current_version = '2.1.1';
                break;
                
            case '2.1.1':
            case '2.1.2':
                if (isset($_UPDATES[$current_version])) {
                    $_SQL = $_UPDATES[$current_version];
                    foreach ($_SQL as $sql) {
                        DB_query($sql);
                    }
                }
                
                // Add status column for campaign pause/resume
                $check_status = DB_query("SHOW COLUMNS FROM {$_TABLES['hello']} LIKE 'status'");
                if (DB_numRows($check_status) == 0) {
                    DB_query("ALTER TABLE {$_TABLES['hello']} ADD COLUMN status tinyint(1) NOT NULL DEFAULT 0");
                }
                
                // Add strict_throttling (hourly_limit) if missing
                require_once $_CONF['path_system'] . 'classes/config.class.php';
                $c = config::get_instance();
                if (!isset($_CONF['hello']['hourly_limit'])) {
                    $c->add('hourly_limit', 150, 'text', 0, 0, 0, 20, true, 'hello', 0);
                }
                
                $current_version = '2.1.3';
                break;
                
            case '2.1.3':
                $current_version = '2.1.4';
                break;
            case '2.1.4':
                $current_version = '2.2.0';
                break;
                
            case '2.2.0':
                if (isset($_UPDATES['2.2.0'])) {
                    foreach ($_UPDATES['2.2.0'] as $sql) {
                        DB_query($sql);
                    }
                }

                $c = config::get_instance();
                $c->add('track_clicks', 1, 'select', 0, 0, 0, 30, true, 'hello');
                $c->add('track_opens', 1, 'select', 0, 0, 0, 40, true, 'hello');

                $current_version = '2.2.1';
                break;

            case '2.2.1':
                if (isset($_UPDATES['2.2.1'])) {
                    foreach ($_UPDATES['2.2.1'] as $sql) {
                        DB_query($sql);
                    }
                }

                $kind_column = DB_query("SHOW COLUMNS FROM {$_TABLES['hello']} LIKE 'kind'");
                if (DB_numRows($kind_column) == 0) {
                    DB_query("ALTER TABLE {$_TABLES['hello']} ADD COLUMN kind varchar(16) NOT NULL default 'campaign' AFTER status");
                }

                // 2.3.0: browser-triggered queue processing is opt-in.
                $c = config::get_instance();
                $c->add('enable_auto_cron', 0, 'select', 0, 0, 0, 50, true, 'hello', 0);

                $current_version = '2.3.0';
                break;

            case '2.3.0':
                $c = config::get_instance();
                $c->add('suspended_domains', '', 'text', 0, 0, NULL, 70, true, 'hello', 0);
                $current_version = '2.3.1';
                break;
            case '2.3.1':
                $done = true;
                break;
                
            default:
                $done = true;
                break;
        }
    }

    // update plugin version number
    $inst_parms = plugin_autoinstall_hello('hello');
    $pi_gl_version = $inst_parms['info']['pi_gl_version'];

    DB_query("UPDATE {$_TABLES['plugins']} SET pi_version = '$code_version', pi_gl_version = '$pi_gl_version' WHERE pi_name = 'hello'");
    return true;
}

/**
 * Returns admin menu display
 *
 * Generates the admin menu from the template and returns the result as a string of HTML
 *
 * @return string HTML of admin menu
 * @todo add support for pending (physical) transaction, not fully implemented
 */
function hello_admin_menu($title = '', $instructions = '', $icon = '') {
    global $_CONF, $_TABLES, $LANG_HELLO01;
    require_once $_CONF['path_system'] . 'lib-admin.php';

    if (empty($title)) {
        $title = $LANG_HELLO01['block_headline'];
    }

    $display = COM_startBlock($title, '', COM_getBlockTemplate('_admin_block', 'header'));

    // Count all queued recipients, including scheduled and paused campaigns.
    $queue_count = (int) DB_getItem($_TABLES['hello_queue'], 'COUNT(*)');
    $queue_label = $LANG_HELLO01['manual'];
    if ($queue_count > 0) {
        $queue_label .= ' (' . $queue_count . ')';
    }

    $menu_arr = array(
        array('url'  => $_CONF['site_admin_url'] . '/plugins/hello/index.php',
              'text' => $LANG_HELLO01['homepage_label']),
        array('url'  => $_CONF['site_admin_url'] . '/plugins/hello/email_group.php',
              'text' => $LANG_HELLO01['send_email_group']),
        array('url'  => $_CONF['site_admin_url'] . '/plugins/hello/read_email.php',
              'text' => $LANG_HELLO01['read_email']),
        array('url'  => $_CONF['site_admin_url'] . '/plugins/hello/subscribers.php',
              'text' => $LANG_HELLO01['crm_dashboard']),
        array('url'  => $_CONF['site_admin_url'] . '/plugins/hello/subscription_events.php',
              'text' => $LANG_HELLO01['subscription_events']),
        array('url'  => $_CONF['site_admin_url'] . '/plugins/hello/manual.php',
              'text' => $queue_label),
        array('url'  => $_CONF['site_admin_url'] . '/plugins/hello/bounces.php',
              'text' => $LANG_HELLO01['bounces']),
        array('url'  => $_CONF['site_admin_url'] . '/configuration.php?conf_group=hello',
              'text' => $LANG_HELLO01['configuration']),
        array('url'  => $_CONF['site_admin_url'] . '/plugins/hello/help.php',
              'text' => $LANG_HELLO01['help_label'])
    );
    
    if (SEC_hasRights('user.mail')) {
        array_splice($menu_arr, 1, 0, array(array(
            'url' => $_CONF['site_admin_url'] . '/plugins/hello/digest.php',
            'text' => $LANG_HELLO01['digest_menu']
        )));
    }

    // Add CSRF token for config form submission ? No, ADMIN_createMenu generates anchor links.
    // Wait, the configuration link in Geeklog admin might need to be a POST if it's the config page.
    // Actually, GET /configuration.php?conf_group=hello works fine in Geeklog!
    
    if (empty($icon)) {
        $icon = $_CONF['site_admin_url'] . '/plugins/hello/images/hello.png';
    }
    
    $display .= ADMIN_createMenu($menu_arr, $instructions, $icon);
    $warning = HELLO_mailEncodingWarning();
    if ($warning !== '') {
        $display .= '<details class="hello-details"><summary>' . $LANG_HELLO01['encoding_warning_title'] . ' &#9888;</summary>' . $warning . '</details>';
    }

    // return results
    return $display;
}

/** Render the normal left navigation, without right blocks, for this request only. */
function HELLO_adminDocument($content)
{
    global $_CONF;
    $url = htmlspecialchars($_CONF['site_admin_url'] . '/plugins/hello/hello-admin.css', ENT_QUOTES, 'UTF-8');
    $had_setting = array_key_exists('show_right_blocks', $_CONF);
    $previous_setting = $had_setting ? $_CONF['show_right_blocks'] : null;

    // Geeklog treats rightblock=0 as "follow site configuration", not as
    // a forced off switch. Leave the default left-block renderer in place.
    $_CONF['show_right_blocks'] = false;
    try {
        return COM_createHTMLDocument($content, array(
            'what' => 'menu',
            'rightblock' => 0,
            'headercode' => '<link rel="stylesheet" type="text/css" href="' . $url . '" />'
        ));
    } finally {
        if ($had_setting) {
            $_CONF['show_right_blocks'] = $previous_setting;
        } else {
            unset($_CONF['show_right_blocks']);
        }
    }
}

/**
 * Report mail encoding problems without changing the site's configuration or locale.
 * The probe mirrors Geeklog's byte-level control character filter.
 */
function HELLO_mailEncodingWarning()
{
    global $_CONF, $LANG_HELLO01;

    $configured_locale = isset($_CONF['locale']) ? (string) $_CONF['locale'] : '';
    $actual_locale = (string) setlocale(LC_CTYPE, 0);
    $site_charset = COM_getCharset();
    $mail_charset = empty($_CONF['mail_charset']) ? $site_charset : $_CONF['mail_charset'];

    $sample = "\xF0\x9F\x93\x9A \xC3\x89";
    $locale_unsafe = preg_replace('/[[:cntrl:]]/', '', $sample) !== $sample
        || (preg_match('/utf-?8/i', $configured_locale)
            && !preg_match('/utf-?8/i', $actual_locale));
    $site_utf8 = strtolower(str_replace('-', '', trim($site_charset))) === 'utf8';
    $mail_utf8 = strtolower(str_replace('-', '', trim($mail_charset))) === 'utf8';

    $warnings = array();
    if ($locale_unsafe) {
        $warnings[] = $LANG_HELLO01['encoding_warning_locale'];
    }
    if (!$site_utf8) {
        $warnings[] = $LANG_HELLO01['encoding_warning_site'];
    }
    if (!$mail_utf8) {
        $warnings[] = $LANG_HELLO01['encoding_warning_mail'];
    }
    if (empty($warnings)) {
        return '';
    }

    $message = '<ul>';
    foreach ($warnings as $warning) {
        $message .= '<li>' . $warning . '</li>';
    }
    $message .= '</ul><p>' . sprintf($LANG_HELLO01['encoding_warning_values'],
        htmlspecialchars($configured_locale, ENT_QUOTES | ENT_SUBSTITUTE, 'UTF-8'),
        htmlspecialchars($actual_locale, ENT_QUOTES | ENT_SUBSTITUTE, 'UTF-8'),
        htmlspecialchars($site_charset, ENT_QUOTES | ENT_SUBSTITUTE, 'UTF-8'),
        htmlspecialchars($mail_charset, ENT_QUOTES | ENT_SUBSTITUTE, 'UTF-8')) . '</p>';
    if (SEC_inGroup('Root')) {
        $message .= '<p><a href="' . htmlspecialchars($_CONF['site_admin_url']
            . '/configuration.php?conf_group=Core', ENT_QUOTES, 'UTF-8') . '">'
            . $LANG_HELLO01['encoding_warning_link'] . '</a></p>';
    }

    return COM_showMessageText($message, $LANG_HELLO01['encoding_warning_title']);
}

function HELLO_undoSpecialChars( $string )
{
    $string = (string) $string;
    $string = str_replace( '&#36;',     '$', $string );
    $string = str_replace( '&#123;',    '{', $string );
    $string = str_replace( '&#125;',    '}', $string );
    $string = str_replace( '&gt;',      '>', $string );
    $string = str_replace( '&lt;',      '<', $string );
    $string = str_replace( '&quot;',    '"', $string );
    $string = str_replace( '&nbsp;',    ' ', $string );
    $string = str_replace( '&amp;',     '&', $string );
    $string = str_replace( '&Agrave;',  'A', $string );
    $string = str_replace( '&agrave;',  'à', $string );
    $string = str_replace( '&Acirc;',   'A', $string );
    $string = str_replace( '&acirc;',   'â', $string );
    $string = str_replace( '&Ccedil;',  'C', $string );
    $string = str_replace( '&ccedil;',  'ç', $string );
    $string = str_replace( '&Egrave;',  'E', $string );
    $string = str_replace( '&egrave;',  'è', $string );
    $string = str_replace( '&Eacute;',  'E', $string );
    $string = str_replace( '&eacute;',  'é', $string );
    $string = str_replace( '&Ecirc;',   'E', $string );
    $string = str_replace( '&ecirc;',   'ê', $string );
    $string = str_replace( '&Euml;',    'E', $string );
    $string = str_replace( '&euml;',    'ë', $string );
    $string = str_replace( '&Icirc;',   'I', $string );
    $string = str_replace( '&icirc;',   'î', $string );
    $string = str_replace( '&Iuml;',    'I', $string );
    $string = str_replace( '&iuml;',    'ï', $string );
    $string = str_replace( '&Ocirc;',   'O', $string );
    $string = str_replace( '&ocirc;',   'ô', $string );
    $string = str_replace( '&OElig;',  'OE', $string );
    $string = str_replace( '&oelig;',  'oe', $string );
    $string = str_replace( '&Ugrave;',  'U', $string );
    $string = str_replace( '&ugrave;',  'ù', $string );
    $string = str_replace( '&Ucirc;',   'U', $string );
    $string = str_replace( '&ucirc;',   'û', $string );
    $string = str_replace( '&Uuml;',    'U', $string );
    $string = str_replace( '&uuml;',    'ü', $string );
    $string = str_replace( '&#376;',    'Y', $string );
    $string = str_replace( '&yuml;',    'ÿ', $string );
    $string = str_replace( '&rsquo;',  '\'', $string );
 
    return( $string );
}

/**
* Send an email.
*
* All emails sent by hello plugin are sent through this function.
*
* NOTE: Please note that using CC: will expose the email addresses of
*       all recipients. Use with care.
*
* @param    string      $to         recipients name and email address
* @param    string      $subject    subject of the email
* @param    string      $message    the text of the email
* @param    string      $from       (optional) sender of the the email
* @param    boolean     $html       (optional) true if to be sent as HTML email
* @param    int         $priority   (optional) add X-Priority header, if > 0
* @param    mixed       $optional   (optional) other headers or CC:
* @return   boolean                 true if successful,  otherwise false
*
*/



/**
 * Prepare one approved digest batch under a database advisory lock.
 * A preparing campaign is excluded from the delivery queue (status=2).
 */
function HELLO_digestPreparationLockName()
{
    global $_TABLES;
    return DB_escapeString('hello_digest_' . substr(md5($_TABLES['hello']), 0, 24));
}

/** Count recipients using the same eligibility rules as digest preparation. */
function HELLO_digestRecipientCount($cursor = null)
{
    global $_TABLES;
    $prefs = isset($_TABLES['user_attributes']) ? $_TABLES['user_attributes'] : $_TABLES['userprefs'];
    $users = $_TABLES['users'];
    $sql = "SELECT COUNT(DISTINCT u.uid) AS total FROM $users u INNER JOIN $prefs p ON p.uid=u.uid"
        . " WHERE u.uid > 1 AND u.status=3 AND u.email<>'' AND p.emailfromadmin=1"
        . " AND NOT EXISTS (SELECT 1 FROM {$_TABLES['hello_subscriptions']} hs WHERE hs.uid=u.uid AND hs.scope='digest' AND hs.subscribed=0)";
    if ($cursor !== null) {
        $sql .= " AND u.uid <= " . (int) $cursor;
    }
    $res = DB_query($sql, 1);
    if (!$res) {
        return null;
    }
    $row = DB_fetchArray($res);
    return (int) $row['total'];
}

/** Ensure the snapshot column also exists on installations already running 2.3.0. */
/** Preparation progress is based on eligible recipients examined, not queued messages. */
function HELLO_digestProgressHtml($id, $queued)
{
    global $_TABLES, $LANG_HELLO01;
    $id = (int) $id;
    $payload = json_decode((string) DB_getItem($_TABLES['hello'], 'content', "hello_id=$id"), true);
    $cursor = isset($payload['cursor']) ? (int) $payload['cursor'] : 0;
    $total = HELLO_digestRecipientCount();
    $processed = HELLO_digestRecipientCount($cursor);
    $html = '<strong>' . $LANG_HELLO01['digest_preparing'] . '</strong><br>';
    if ($total !== null && $processed !== null && $total > 0) {
        $percent = min(100, (int) floor(100 * $processed / $total));
        $html .= sprintf($LANG_HELLO01['digest_progress'], $processed, $total, $percent);
        $html .= '<progress value="' . $processed . '" max="' . $total . '" style="display:block;width:100%;max-width:260px;"></progress>';
    }
    return $html . '<small>' . sprintf($LANG_HELLO01['digest_prepared_count'], (int) $queued) . '</small>';
}

function HELLO_ensureDigestPreviewColumn()
{
    global $_TABLES;
    static $ready = false;
    if ($ready) {
        return true;
    }
    $res = DB_query("SHOW COLUMNS FROM {$_TABLES['hello']} LIKE 'digest_preview'", 1);
    if ($res && DB_numRows($res) > 0) {
        $ready = true;
    } elseif ($res) {
        $ready = (bool) DB_query("ALTER TABLE {$_TABLES['hello']} ADD COLUMN digest_preview MEDIUMTEXT NULL", 1);
    }
    return $ready;
}

/** Schema for an immutable editorial snapshot and selection, independent of recipient examples. */
function HELLO_ensureEditorialColumns()
{
    global $_TABLES;
    static $ready = false;
    if ($ready) { return true; }
    foreach (array('digest_editorial','digest_selection') as $column) {
        $res = DB_query("SHOW COLUMNS FROM {$_TABLES['hello']} LIKE '$column'",1);
        if (!$res || (!DB_numRows($res) && !DB_query("ALTER TABLE {$_TABLES['hello']} ADD COLUMN $column MEDIUMTEXT NULL",1))) {
            return false;
        }
    }
    $ready = true;
    return true;
}

/** Same topic permission and email preference intersection used by delivery. */
function HELLO_digestStoryTopics($uid, $etids, $editorial = false)
{
    global $_TABLES;
    $uid = (int) $uid;
    $etids = trim((string) $etids);
    $res = DB_query("SELECT tid FROM {$_TABLES['topics']}" . COM_getPermSQL('WHERE',$uid));
    $allowed = array();
    if (!$res) { return array('allowed'=>array(),'preferred'=>array(),'opt_out'=>$etids==='-'); }
    for ($i=0;$i<DB_numRows($res);$i++) { $row=DB_fetchArray($res); $allowed[] = $row['tid']; }
    $preferred = $editorial || $etids === '' ? $allowed : array_values(array_intersect($allowed, preg_split('/\s+/', $etids)));
    return array('allowed'=>$allowed,'preferred'=>$preferred,'opt_out'=>$etids==='-');
}

/** Distinguish topic ACLs from subscription preferences using the delivery rules. */
function HELLO_digestTopicReason($assigned,$topics)
{
    if ($topics['opt_out']) { return 'topics_optout'; }
    if (!$assigned) { return 'no_topic'; }
    if (!array_intersect($assigned,$topics['allowed'])) { return 'topic_permission'; }
    if (!array_intersect($assigned,$topics['preferred'])) { return 'topic_preference'; }
    return 'eligible';
}

/** Inspect a native article using current data only; never claim historical ACLs. */
function HELLO_digestArticleDiagnosis($uid,$sid,$selection)
{
    global $_TABLES;
    $uid = (int)$uid;
    $raw_sid = (string)$sid;
    $sid = DB_escapeString($raw_sid);
    $prefs = isset($_TABLES['user_attributes']) ? $_TABLES['user_attributes'] : $_TABLES['userprefs'];
    $has = DB_query("SHOW COLUMNS FROM $prefs LIKE 'etids'",1);
    $etids = $has && DB_numRows($has) ? 'p.etids' : "'' AS etids";
    $res = DB_query("SELECT u.uid,u.status,u.email,p.emailfromadmin,$etids FROM {$_TABLES['users']} u
        LEFT JOIN $prefs p ON p.uid=u.uid WHERE u.uid=$uid",1);
    if (!$res || !DB_numRows($res)) { return 'user_missing'; }
    $user = DB_fetchArray($res);
    if ($uid<=1 || (int)$user['status']!==3 || trim($user['email'])==='') { return 'user_inactive'; }
    if ((int)$user['emailfromadmin']!==1) { return 'mail_disabled'; }
    if ((int)DB_getItem($_TABLES['hello_subscriptions'],'COUNT(*)',"uid=$uid AND scope='digest' AND subscribed=0")>0) { return 'unsubscribed'; }
    if (is_array($selection)) {
        if (!in_array('stories',$selection['sources'],true)) { return 'not_selected'; }
        $selected = isset($selection['selected_items']) ? $selection['selected_items'] : array();
        $legacy = isset($selection['selected_sids']) ? $selection['selected_sids'] : array();
        if (($selected || $legacy) && !in_array('stories:'.$raw_sid,$selected,true) && !in_array($raw_sid,$legacy,true)) { return 'not_selected'; }
    }
    $res = DB_query("SELECT draft_flag,date FROM {$_TABLES['stories']} WHERE sid='$sid'",1);
    if (!$res || !DB_numRows($res)) { return 'article_missing'; }
    $story = DB_fetchArray($res);
    if ((int)$story['draft_flag']!==0 || strtotime($story['date'])>time()) { return 'draft_future'; }
    if (is_array($selection) && isset($selection['since']) && strtotime($story['date'])<strtotime($selection['since'])) { return 'outside_period'; }
    $topics = HELLO_digestStoryTopics($uid,$user['etids'],is_array($selection) && !empty($selection['editorial']));
    $res = DB_query("SELECT tid FROM {$_TABLES['topic_assignments']} WHERE type='article' AND id='$sid'",1);
    $assigned = array();
    if ($res) { while ($row = DB_fetchArray($res)) { $assigned[] = $row['tid']; } }
    $reason = HELLO_digestTopicReason($assigned,$topics);
    if ($reason!=='eligible') {
        if ($reason==='topic_permission' && !empty($selection['promotions'][$raw_sid])) { return 'promotional'; }
        return $reason;
    }
    $res = DB_query("SELECT s.sid FROM {$_TABLES['stories']} s WHERE s.sid='$sid'" . COM_getPermSQL('AND',$uid,2,'s'),1);
    return $res && DB_numRows($res) ? 'eligible' : (!empty($selection['promotions'][$raw_sid]) ? 'promotional' : 'article_permission');
}

/** Freeze only explicitly approved titles and links; never copy protected excerpts or images. */
function HELLO_digestApprovedPromotions($sids,$since,$uid)
{
    global $_TABLES;
    if (!$sids || $uid<=1) { return array(); }
    $topics = HELLO_digestStoryTopics($uid,'',true);
    if (!$topics['allowed']) { return array(); }
    $quoted = array_map(function($value) { return "'" . DB_escapeString($value) . "'"; },$sids);
    $topicsql = array_map(function($value) { return "'" . DB_escapeString($value) . "'"; },$topics['allowed']);
    $safe_since = DB_escapeString($since);
    $res = DB_query("SELECT DISTINCT s.sid,s.title FROM {$_TABLES['stories']} s, {$_TABLES['topic_assignments']} ta
        WHERE s.sid IN (" . implode(',',$quoted) . ") AND s.draft_flag=0 AND s.date<=NOW() AND s.date>='$safe_since'
        AND ta.type='article' AND ta.id=s.sid AND ta.tid IN (" . implode(',',$topicsql) . ")"
        . COM_getPermSQL('AND',(int)$uid,2,'s'),1);
    $approved = array();
    if ($res) {
        for ($i=0;$i<DB_numRows($res);$i++) {
            $row=DB_fetchArray($res);
            $approved[$row['sid']] = trim(html_entity_decode(strip_tags($row['title']),ENT_QUOTES,'UTF-8'));
        }
    }
    return $approved;
}

function HELLO_digestPromotionCard($sid,$title)
{
    global $_CONF,$LANG_HELLO01;
    $url=htmlspecialchars($_CONF['site_url'].'/article.php?story='.rawurlencode($sid),ENT_QUOTES,'UTF-8');
    return '<div style="border-bottom:1px solid #eee;padding:20px 0;">'
        . '<p style="font-size:12px;color:#7f8c8d;">'.$LANG_HELLO01['digest_promotion_reserved'].'</p>'
        . '<h3 style="font-size:20px;margin:5px 0 10px;">'.htmlspecialchars($title,ENT_QUOTES,'UTF-8').'</h3>'
        . '<p>'.$LANG_HELLO01['digest_promotion_text'].'</p>'
        . '<a data-hello-promotion="1" href="'.$url.'" style="display:inline-block;padding:8px 15px;background:#2980b9;color:#fff;text-decoration:none;border-radius:4px;">'
        .$LANG_HELLO01['digest_promotion_cta'].'</a></div>';
}

/** Verify the generated article CTA in an individual archived message. */
function HELLO_digestArchiveHasArticle($body,$sid)
{
    global $_CONF;
    $url = $_CONF['site_url'] . '/article.php?story=' . rawurlencode($sid);
    return strpos($body,'href="' . $url . '"')!==false || strpos($body,"href='" . $url . "'")!==false;
}

function HELLO_digestArchiveHasPromotion($body,$sid)
{
    global $_CONF;
    $url=htmlspecialchars($_CONF['site_url'].'/article.php?story='.rawurlencode($sid),ENT_QUOTES,'UTF-8');
    return strpos($body,'data-hello-promotion="1" href="'.$url.'"')!==false;
}

/** Remove tracking and active recipient-specific links from the archived sample. */
function HELLO_safeDigestPreview($html)
{
    $html = preg_replace('~<img\\b[^>]*\\bsrc\\s*=\\s*["\\\'][^"\\\']*/hello/track\\.php[^"\\\']*["\\\'][^>]*>~i', '', (string) $html);
    return preg_replace('~\\s+href\\s*=\\s*(?:"[^"]*"|\\\'[^\\\']*\\\'|[^\\s>]+)~i', '', $html);
}

/** Persist the first actual queued message before delivery removes it. */
function HELLO_archiveDigestPreview($id)
{
    global $_TABLES;
    $id = (int) $id;
    if (!HELLO_ensureDigestPreviewColumn()) {
        return false;
    }
    $res = DB_query("SELECT digest_preview FROM {$_TABLES['hello']} WHERE hello_id=$id", 1);
    if (!$res || !DB_numRows($res)) {
        return false;
    }
    $row = DB_fetchArray($res);
    if (!empty($row['digest_preview'])) {
        return true;
    }
    $sample = DB_query("SELECT content FROM {$_TABLES['hello_queue']} WHERE hello_id=$id ORDER BY uid ASC, id ASC LIMIT 1", 1);
    if (!$sample || !DB_numRows($sample)) {
        return true;
    }
    $row = DB_fetchArray($sample);
    $html = DB_escapeString(HELLO_safeDigestPreview($row['content']));
    return (bool) DB_query("UPDATE {$_TABLES['hello']} SET digest_preview='$html' WHERE hello_id=$id", 1);
}

/** Display a read-only email document isolated from the admin theme. */
function HELLO_renderDigestPreview($preview)
{
    global $LANG_HELLO01;
    static $frame_number = 0;
    $frame_id = 'hello-digest-preview-frame-' . (++$frame_number);
    $display = '';
    // Isolate email styles and untrusted article HTML from the admin page.
    // Scripts and forms stay sandboxed. Same-origin access is only needed
    // by the parent to measure the rendered document.
    $head = '<head><base target="_blank"><meta http-equiv="Content-Security-Policy" content="default-src \'none\'; '
        . 'img-src https: http: data:; style-src \'unsafe-inline\'; base-uri \'none\'; form-action \'none\'"></head>';
    $preview = str_replace('<html>', '<html>' . $head, $preview);
    // Keep the preview usable even if an older admin stylesheet is cached.
    $display .= '<iframe id="' . $frame_id . '" class="hello-digest-preview-frame" sandbox="allow-same-origin" width="100%" height="900"'
         . ' style="display:block;width:100%;max-width:100%;height:85vh;min-height:0;'
        . 'box-sizing:border-box;border:1px solid #aaa6;background:#f4f4f4;" title="'
        . htmlspecialchars($LANG_HELLO01['digest_preview_title'], ENT_QUOTES, 'UTF-8')
        . '" srcdoc="' . htmlspecialchars($preview, ENT_QUOTES | ENT_SUBSTITUTE, 'UTF-8') . '"></iframe>';
    $display .= '<script>(function(){'
        . 'var frame=document.getElementById("' . $frame_id . '");'
        . 'if(!frame){return;}var observer;'
        . 'function fit(){try{var doc=frame.contentDocument;'
        . 'if(!doc||doc.URL!=="about:srcdoc"||!doc.body){return;}'
        . 'var h=Math.ceil(doc.body.getBoundingClientRect().height)+2;'
        . 'if(h>2&&frame.style.height!==h+"px"){frame.style.height=h+"px";}'
        . '}catch(e){}}'
        . 'function ready(){try{if(observer){observer.disconnect();}'
        . 'var doc=frame.contentDocument;if(!doc||doc.URL!=="about:srcdoc"||!doc.body){return;}'
        . 'fit();if(typeof ResizeObserver!=="undefined"){observer=new ResizeObserver(fit);'
        . 'observer.observe(doc.body);}'
        . 'var imgs=doc.images;for(var i=0;i<imgs.length;i++){imgs[i].addEventListener("load",fit);imgs[i].addEventListener("error",fit);}'
        . '}catch(e){}}'
        . 'frame.addEventListener("load",ready);window.addEventListener("resize",fit);ready();'
        . '})();</script>';
    return $display;
}

function HELLO_prepareDigestQueue()
{
    global $_TABLES;

    $lockName = HELLO_digestPreparationLockName();
    $lock = DB_query("SELECT GET_LOCK('$lockName', 0) AS acquired", 1);
    if (!$lock || !(int) DB_fetchArray($lock)['acquired']) {
        return;
    }
    try {
        $res = DB_query("SELECT hello_id, creation, content FROM {$_TABLES['hello']} WHERE kind='digest' AND status=2 ORDER BY hello_id LIMIT 1", 1);
        if (!$res || DB_numRows($res) === 0) {
            return;
        }
        $row = DB_fetchArray($res);
        $id = (int) $row['hello_id'];
        $payload = json_decode($row['content'], true);
        if (!is_array($payload) || !isset($payload['options'], $payload['cursor'], $payload['summary'])) {
            COM_errorLog('Hello digest: invalid preparation state for campaign ' . $id);
            return;
        }
        $job = array('id' => $id, 'creation' => $row['creation'], 'cursor' => (int) $payload['cursor']);
        $progress = HELLO_emailUserTopics(false, false, $payload['options'], false, $job);
        if (!is_array($progress)) {
            throw new RuntimeException('Unable to prepare approved digest');
        }
        $quantity = (int) DB_getItem($_TABLES['hello_queue'], 'COUNT(*)', "hello_id = $id");
        if ($quantity > 0 && !HELLO_archiveDigestPreview($id)) {
            COM_errorLog('Hello: unable to archive digest preview for campaign ' . $id);
        }
        if ($progress['done']) {
            $summary = DB_escapeString($payload['summary']);
            DB_query("UPDATE {$_TABLES['hello']} SET status=0, quantity=$quantity, content='$summary' WHERE hello_id=$id AND status=2");
        } else {
            $payload['cursor'] = $progress['cursor'];
            $state = DB_escapeString(json_encode($payload, JSON_UNESCAPED_UNICODE));
            DB_query("UPDATE {$_TABLES['hello']} SET quantity=$quantity, content='$state' WHERE hello_id=$id AND status=2");
        }
    } catch (Exception $e) {
        COM_errorLog('Hello digest preparation: ' . $e->getMessage());
    } catch (Throwable $e) {
        COM_errorLog('Hello digest preparation: ' . $e->getMessage());
    } finally {
        DB_query("SELECT RELEASE_LOCK('$lockName')", 1);
    }
}

require_once __DIR__ . '/delivery.inc';
require_once __DIR__ . '/retry.inc';

function HELLO_send_hello($manual = false) {
    global $_TABLES;
    HELLO_prepareDigestQueue();
    $lockName = DB_escapeString('hello_send_' . md5($_TABLES['hello_queue']));
    $lock = DB_query("SELECT GET_LOCK('$lockName', 0) AS acquired", 1);
    if (!$lock || !($row = DB_fetchArray($lock)) || (int) $row['acquired'] !== 1) {
        return null;
    }
    try {
        return HELLO_sendQueue($manual);
    } finally {
        DB_query("SELECT RELEASE_LOCK('$lockName')", 1);
    }
}

function HELLO_sendQueue($manual = false) {
    global $_CONF, $_TABLES, $_USER, $LANG_HELLO01, $_HE_CONF;

    if (!HELLO_deliveryReady() || !HELLO_retryReady()) {
        COM_errorLog('Hello: delivery journal unavailable; queue paused.');
        return null;
    }
    HELLO_retryPurge();
    $policy = HELLO_deliveryPolicy();
    $domain_state = HELLO_deliveryState($policy);
    if ($domain_state === false) {
        return null;
    }
    $results = 0;
    $sujet = '';
    $h = 0;

    set_time_limit(260);
    $heure_script = date('YmdHi', time());
    
    // Check hourly limit guardrail
    $hourly_limit = isset($_HE_CONF['hourly_limit']) ? (int) $_HE_CONF['hourly_limit'] : 150;
    $current_time = time();
    $reset_time = (int) DB_getItem($_TABLES['vars'], 'value', "name='hello_hourly_reset'");
    $count = (int) DB_getItem($_TABLES['vars'], 'value', "name='hello_hourly_count'");
    
    // Reset counter if time has passed
    if (empty($reset_time) || $current_time > $reset_time) {
        $reset_time = $current_time + 3600; // Reset in 1 hour
        DB_query("REPLACE INTO {$_TABLES['vars']} (name, value) VALUES ('hello_hourly_reset', '$reset_time')");
        DB_query("REPLACE INTO {$_TABLES['vars']} (name, value) VALUES ('hello_hourly_count', '0')");
        $count = 0;
    }
    
    $allowed_to_send = $hourly_limit - $count;
    
    if ($allowed_to_send <= 0) {
        // We hit the hard limit for this hour, abort.
        return ($manual) ? '<p>' . sprintf($LANG_HELLO01['hourly_quota_reached'], $hourly_limit) . '</p>' : null;
    }
    
    // Dynamic batch size to never exceed the limit
    $max_email_pref = isset($_HE_CONF['max_email']) ? (int) $_HE_CONF['max_email'] : 10;
    $batch_size = min($max_email_pref, $allowed_to_send);

    $suspended = HELLO_suspendedDomains();
    if ($suspended === false) {
        COM_errorLog('Hello: invalid suspended domain configuration; queue paused.');
        return null;
    }
    $excluded = array_map(function ($domain) {
        return "'" . DB_escapeString($domain) . "'";
    }, $suspended);
    foreach ($domain_state as $domain => $state) {
        if (HELLO_domainBlocked($state, $policy)) {
            $excluded[] = "'" . DB_escapeString($domain) . "'";
        }
    }
    $domain_filter = empty($excluded) ? '' : " AND LOWER(TRIM(SUBSTRING_INDEX(q.destinataire, '@', -1))) NOT IN (" . implode(',', $excluded) . ")";
    $sql = "SELECT q.*, h.kind AS hello_kind FROM {$_TABLES['hello_queue']} q "
         . "INNER JOIN {$_TABLES['hello']} h ON q.hello_id = h.hello_id "
         . "WHERE q.creation <= " . $heure_script . " AND h.status = 0 "
         . $domain_filter . " ORDER BY q.uid ASC, q.creation ASC, q.id ASC LIMIT 0, $batch_size";

    $res = DB_query($sql);
    $successful_ids = array();
    $successful_campaigns = array();
    $digest_preview_checked = array();

    while ($A = DB_fetchArray($res)) {
        if ($sujet != '' && $A['subject'] != $sujet) {
            COM_errorLog($sujet . ' | ' . $LANG_HELLO01['hello_sent'] . ' ' . $results . ' ' . $LANG_HELLO01['contacts']);
        }

        $destinataire = $A['destinataire'];
        if (HELLO_domainSuspended($destinataire)) {
            continue;
        }
        $domain = HELLO_deliveryDomain($destinataire);
        if (!isset($domain_state[$domain])) {
            $domain_state[$domain] = array('attempts' => 0, 'rejects' => 0, 'until' => 0);
        }
        if (HELLO_domainBlocked($domain_state[$domain], $policy)) {
            continue;
        }
        $sujet = $A['subject'];
        $message = $A['content'];

        $html = true;
        $priority = isset($A['priority']) ? (int) $A['priority'] : 0;
        $from = isset($A['expediteur']) ? $A['expediteur'] : '';

        // Generate unsubscribe link for headers
        $uid = isset($A['uid']) ? (int)$A['uid'] : 0;
        $hello_id = isset($A['hello_id']) ? (int)$A['hello_id'] : 0;
        $hash = MD5($destinataire."fFersh66");
        if (isset($A['hello_kind']) && in_array($A['hello_kind'], array('digest','retry_digest'), true) && !isset($digest_preview_checked[$hello_id])) {
            $digest_preview_checked[$hello_id] = true;
            if (!HELLO_archiveDigestPreview($hello_id)) {
                COM_errorLog('Hello: unable to archive digest preview for campaign ' . $hello_id);
            }
        }
        $unsubscribe_scope = HELLO_retryScope($A['hello_kind']);
        $is_retry = HELLO_isRetryKind($A['hello_kind']);
        if ($is_retry && !HELLO_retryEligible($uid, $destinataire, $unsubscribe_scope)) {
            DB_query("DELETE FROM {$_TABLES['hello_queue']} WHERE id=" . (int) $A['id']);
            continue;
        }
        $unsubscribe_url = $_CONF['site_url'] . '/hello/unsubscribe.php?h=' . $hash
            . '&u=' . $uid . '&hid=' . $hello_id . '&scope=' . $unsubscribe_scope;
        
        // --- 1. Variable Replacement ---
        if (!$is_retry && $uid > 1) {
            $userinfo = DB_fetchArray(DB_query("SELECT username, fullname FROM {$_TABLES['users']} WHERE uid = $uid"));
            $username = $userinfo['username'];
            $fullname = empty($userinfo['fullname']) ? $userinfo['username'] : $userinfo['fullname'];
            $message = str_replace(array('[USERNAME]', '[FULLNAME]'), array($username, $fullname), $message);
        }
        
        if (!$is_retry && !HELLO_retrySnapshot($A, $message)) {
            COM_errorLog('Hello: unable to archive recipient message; stopping batch.');
            break;
        }

        // --- 2. URL Rewriting for Clicks ---
        // Store destinations server-side and expose only a short opaque token.
        // This avoids long Base64 redirect URLs that can look suspicious to
        // anti-phishing filters and may exceed SMTP line-length limits.
        $track_clicks = !isset($_HE_CONF['track_clicks']) || (bool) $_HE_CONF['track_clicks'];
        if ($track_clicks) {
            $message = HELLO_rewriteTrackedLinks($message, $hello_id, $uid);
        }

        // Keep HTML source readable and SMTP-friendly. Long one-line HTML can
        // exceed the RFC 5322 line limit and be folded inside attributes.
        $message = HELLO_prepareHtmlForEmail($message);
        
        $optional = array(
            'List-Unsubscribe' => '<' . $unsubscribe_url . '>',
            'List-Unsubscribe-Post' => 'List-Unsubscribe=One-Click'
        );

        $result = HELLO_mail($destinataire, $sujet, $message, $from, $html, $priority, $optional);

        if ($result === null) {
            continue; // Administrative suspension, not a transport failure.
        }
        $domain_state[$domain]['attempts']++;
        $h++;
        // A true return only means acceptance by the local mail transport.
        $logged = HELLO_logDelivery($domain, $result ? 'accepted' : 'submit_failed', $hello_id, $uid);
        if (!$logged) {
            COM_errorLog('Hello: cannot record delivery attempt; stopping this batch.');
        }
        if ($result) {
            $results++;
            $successful_ids[] = (int) $A['id'];
            $successful_campaigns[$hello_id] = true;
            
            // Log that the email was successfully sent for CRM stats
            if ($hello_id > 0 && $uid > 1) {
                DB_query("INSERT INTO {$_TABLES['hello_stats']} (hello_id, uid, sent) VALUES ($hello_id, $uid, 1) ON DUPLICATE KEY UPDATE sent = 1");
            }
        } else {
            COM_errorLog('Hello plugin - Error sending email to ' . $destinataire, 1);
            // Unknown transport failure: defer, do not retry in a tight loop.
            $retry = date('YmdHi', time() + 3600);
            DB_query("UPDATE {$_TABLES['hello_queue']} SET creation='$retry' WHERE id=" . (int) $A['id']);
            $domain_state[$domain]['rejects']++;
            if ($policy['threshold'] > 0 && $domain_state[$domain]['rejects'] >= $policy['threshold']) {
                $domain_state[$domain]['until'] = time() + $policy['pause'];
            }
        }
        if (!$logged) { break; }
    }

    if (!empty($successful_ids)) {
        $id_list = implode(',', $successful_ids);
        DB_query("DELETE FROM {$_TABLES['hello_queue']} WHERE id IN ($id_list)");
        foreach (array_keys($successful_campaigns) as $campaign_id) {
            HELLO_recordCompletedDigest($campaign_id);
        }
        
    }
    // Count every submission attempt, including failures.
    $new_count = $count + $h;
    DB_query("REPLACE INTO {$_TABLES['vars']} (name, value) VALUES ('hello_hourly_count', '$new_count')");

    if ($manual) {
        return '<p>' . $results . ' ' . $LANG_HELLO01['email_sent'] . '</p>';
    }
}



/**
 * Prepare HTML for transport without altering rendered content.
 *
 * Breaking only between adjacent tags keeps individual lines comfortably
 * below SMTP's 998-character hard limit in normal newsletter content.
 */
function HELLO_prepareHtmlForEmail($html)
{
    $html = str_replace(array("\r\n", "\r"), "\n", (string) $html);
    $html = preg_replace('/>\s*</', ">\r\n<", $html);
    return $html;
}


/**
 * Build compact Geeklog vars keys for isolated administrator tracking tests.
 */
function HELLO_testTrackingVarName($uid, $context, $event)
{
    $uid = (int) $uid;
    $context_code = ($context === 'digest') ? 'd' : 'c';
    $event_code = ($event === 'open') ? 'o' : 'c';

    return 'he_t' . $context_code . $event_code . '_' . $uid;
}

function HELLO_resetTestTracking($uid, $context)
{
    global $_TABLES;

    $uid = (int) $uid;
    if ($uid <= 1) {
        return;
    }

    $open_name = DB_escapeString(HELLO_testTrackingVarName($uid, $context, 'open'));
    $click_name = DB_escapeString(HELLO_testTrackingVarName($uid, $context, 'click'));

    DB_query("DELETE FROM {$_TABLES['vars']} WHERE name IN ('$open_name', '$click_name')");
}

function HELLO_recordTestTracking($uid, $context, $event)
{
    global $_TABLES;

    $uid = (int) $uid;
    if ($uid <= 1 || ($context !== 'digest' && $context !== 'campaign')
        || ($event !== 'open' && $event !== 'click')) {
        return false;
    }

    $name = DB_escapeString(HELLO_testTrackingVarName($uid, $context, $event));
    $value = date('YmdHis');

    DB_query("REPLACE INTO {$_TABLES['vars']} (name, value) VALUES ('$name', '$value')");

    return !DB_error();
}

function HELLO_getTestTrackingStatus($uid, $context)
{
    global $_TABLES;

    $uid = (int) $uid;
    $status = array('open' => '', 'click' => '');

    if ($uid <= 1) {
        return $status;
    }

    foreach (array('open', 'click') as $event) {
        $name = DB_escapeString(HELLO_testTrackingVarName($uid, $context, $event));
        $status[$event] = DB_getItem($_TABLES['vars'], 'value', "name = '$name'");
    }

    return $status;
}

function HELLO_testTrackingStatusHtml($uid, $context)
{
    global $LANG_HELLO01, $_HE_CONF;

    $status = HELLO_getTestTrackingStatus($uid, $context);
    $context_label = ($context === 'digest')
        ? $LANG_HELLO01['tracking_test_digest']
        : $LANG_HELLO01['tracking_test_campaign'];

    $format_event = function ($value, $success_label, $waiting_label) {
        if (empty($value) || !preg_match('/^\d{14}$/', $value)) {
            return '<span style="color:#8a6d3b;">&#9679; ' . $waiting_label . '</span>';
        }

        $date = substr($value, 0, 4) . '-' . substr($value, 4, 2) . '-' . substr($value, 6, 2)
            . ' ' . substr($value, 8, 2) . ':' . substr($value, 10, 2) . ':' . substr($value, 12, 2);

        return '<span style="color:#1b5e20;">&#10003; ' . $success_label . ' — '
            . htmlspecialchars($date, ENT_QUOTES, 'UTF-8') . '</span>';
    };

    $open_enabled = !isset($_HE_CONF['track_opens']) || (bool) $_HE_CONF['track_opens'];
    $click_enabled = !isset($_HE_CONF['track_clicks']) || (bool) $_HE_CONF['track_clicks'];

    $open_status = $open_enabled
        ? $format_event($status['open'], $LANG_HELLO01['tracking_test_open_ok'], $LANG_HELLO01['tracking_test_open_wait'])
        : '<span style="color:#777;">&#8212; ' . $LANG_HELLO01['tracking_test_open_disabled'] . '</span>';
    $click_status = $click_enabled
        ? $format_event($status['click'], $LANG_HELLO01['tracking_test_click_ok'], $LANG_HELLO01['tracking_test_click_wait'])
        : '<span style="color:#777;">&#8212; ' . $LANG_HELLO01['tracking_test_click_disabled'] . '</span>';

    $html = '<div style="margin:15px 0; padding:14px 16px; border:1px solid #d6d8db; background:#f8f9fa; border-radius:4px;">';
    $html .= '<strong>' . $LANG_HELLO01['tracking_test_title'] . ' — ' . $context_label . '</strong>';
    $html .= '<div style="margin-top:8px;">' . $open_status . '</div>';
    $html .= '<div style="margin-top:5px;">' . $click_status . '</div>';
    $html .= '<div style="margin-top:8px; font-size:12px; color:#666;">'
        . $LANG_HELLO01['tracking_test_help'] . '</div>';
    $html .= '</div>';

    return $html;
}

/**
 * Create a cryptographically opaque click token and store its destination.
 */
function HELLO_createClickToken($url, $hello_id, $uid, $test_mode = false)
{
    global $_TABLES;

    $hello_id = (int) $hello_id;
    $uid = (int) $uid;
    $url = html_entity_decode((string) $url, ENT_QUOTES, 'UTF-8');

    if ($uid <= 1 || !filter_var($url, FILTER_VALIDATE_URL) || (!$test_mode && $hello_id <= 0) || ($test_mode && $hello_id !== 0)) {
        return '';
    }

    $scheme = strtolower((string) parse_url($url, PHP_URL_SCHEME));
    if ($scheme !== 'http' && $scheme !== 'https') {
        return '';
    }

    for ($i = 0; $i < 5; $i++) {
        if (function_exists('random_bytes')) {
            try {
                $token = bin2hex(random_bytes(16));
            } catch (Exception $e) {
                $token = '';
            }
        } else {
            $token = '';
        }

        if ($token === '') {
            if (function_exists('openssl_random_pseudo_bytes')) {
                $bytes = openssl_random_pseudo_bytes(16);
                if ($bytes !== false) {
                    $token = bin2hex($bytes);
                }
            }
        }

        if ($token === '') {
            $token = md5(uniqid((string) mt_rand(), true) . microtime(true));
        }

        $safe_token = DB_escapeString($token);
        $exists = DB_getItem($_TABLES['hello_links'], 'link_id', "token = '$safe_token'");
        if (empty($exists)) {
            $safe_url = DB_escapeString($url);
            $created = date('Y-m-d H:i:s');
            DB_query("INSERT INTO {$_TABLES['hello_links']} (token, hello_id, uid, url, created) "
                . "VALUES ('$safe_token', $hello_id, $uid, '$safe_url', '$created')");
            if (!DB_error()) {
                return $token;
            }
        }
    }

    return '';
}

/**
 * Replace HTTP(S) links with short first-party tracked links.
 */
function HELLO_rewriteTrackedLinks($html, $hello_id, $uid, $test_mode = false, $test_context = 'campaign')
{
    global $_CONF;

    $cache = array();

    return preg_replace_callback("/href=([\'\"])(https?:\/\/[^\'\"]+)\\1/i",
        function ($matches) use ($hello_id, $uid, $test_mode, $test_context, $_CONF, &$cache) {
            $url = html_entity_decode($matches[2], ENT_QUOTES, 'UTF-8');

            if (strpos($url, '/hello/unsubscribe.php') !== false
                || strpos($url, '/hello/track.php') !== false
                || strpos($url, '/hello/click.php') !== false) {
                return $matches[0];
            }

            if (!isset($cache[$url])) {
                $cache[$url] = HELLO_createClickToken($url, $hello_id, $uid, $test_mode);
            }

            if ($cache[$url] === '') {
                return $matches[0];
            }

            $tracked = $_CONF['site_url'] . '/hello/click.php?t=' . rawurlencode($cache[$url]);
            if ($test_mode) {
                $tracked .= '&test=1&k=' . (($test_context === 'digest') ? 'digest' : 'campaign');
            }
            return 'href="' . htmlspecialchars($tracked, ENT_QUOTES, 'UTF-8') . '"';
        }, $html);
}

function HELLO_tagToPlain ($content)
{
    $content = (string) $content;
    if (empty($content)) {
        return '';
    }
    
    $dom = new DOMDocument();
    @$dom->loadHTML(htmlspecialchars($content));

    $anchors = $dom->getElementsByTagName('a');
    $len = $anchors->length;

    if ( $len > 0 ) {
        $i = $len-1;
        while ( $i > -1 ) {
        $anchor = $anchors->item( $i );

        if ( $anchor->hasAttribute('href') ) {
            $href = $anchor->getAttribute('href');
            $regex = '/^http/';

            if ( !preg_match ( $regex, $href ) ) { 
            $i--;
            continue;
            }

            $text = $anchor->nodeValue;
            $textNode = $dom->createTextNode( $text . ' ' . $href);

            $strong = $dom->createElement('a');
            $strong->appendChild( $textNode );

            $anchor->parentNode->replaceChild( $strong, $anchor );
        }
        $i--;
        }
    }

    $altBody = $dom->saveHTML();
    $altBody = str_replace(array("<p>", "</p>", "<br/>"), "\r\n", $altBody);
    $altBody  =  HELLO_undoSpecialChars( strip_tags($altBody ));
	$altBody  =  preg_replace('/\n(\s*\n){2,}/', "\n\n", $altBody);
    return $altBody;
}

/**
* This will email new stories in the topics that the user is interested in
*
* In account information the user can specify which topics for which they
* will receive any new article for in a daily digest.
*
* @return   void
*/
 

/**
 * Make story images safe for email clients.
 *
 * Fixed pixel dimensions from article HTML can reserve an oversized box when
 * remote images are blocked. Remove width/height attributes and CSS dimensions,
 * then apply responsive email-safe styling.
 */
function HELLO_emailSafeImages($html)
{
    return preg_replace_callback('/<img\b[^>]*>/i', function ($matches) {
        $tag = $matches[0];

        // Remove HTML width/height attributes.
        $tag = preg_replace('/\s+(width|height)\s*=\s*(["\']).*?\2/i', '', $tag);
        $tag = preg_replace('/\s+(width|height)\s*=\s*[^\s>]+/i', '', $tag);

        // Remove fixed width/height declarations from an existing style.
        if (preg_match('/\sstyle\s*=\s*(["\'])(.*?)\1/i', $tag, $style_match)) {
            $style = $style_match[2];
            $style = preg_replace('/(?:^|;)\s*(?:width|height|max-width|min-width|max-height|min-height)\s*:[^;]*/i', '', $style);
            $style = trim(preg_replace('/;{2,}/', ';', $style), " ;");
            $safe_style = 'max-width:100%; height:auto; display:block; border:0;';
            if ($style !== '') {
                $safe_style = $style . '; ' . $safe_style;
            }
            $tag = preg_replace('/\sstyle\s*=\s*(["\'])(.*?)\1/i',
                ' style="' . $safe_style . '"', $tag, 1);
        } else {
            $tag = preg_replace('/\s*\/?>$/', ' style="max-width:100%; height:auto; display:block; border:0;">', $tag);
        }

        return $tag;
    }, $html);
}

/**
 * Return the recommended maximum number of content items in one digest.
 *
 * Existing 2.3.0 installations may not yet have the configuration key, so
 * the safe default remains 15 until a later upgrade persists the setting.
 */
function HELLO_getDigestItemLimit()
{
    global $_HE_CONF;

    $limit = isset($_HE_CONF['digest_item_limit'])
        ? (int) $_HE_CONF['digest_item_limit']
        : 15;

    if ($limit < 1) {
        $limit = 15;
    }

    return $limit;
}

/** Default editorial selection window, independent of delivery history. */
function HELLO_getDigestBoundary()
{
    return date('Y-m-d H:i:s', strtotime('-7 days'));
}

/** Historical digest groups were stored as translated labels rather than kind. */
function HELLO_digestCampaignPredicate()
{
    global $LANG_HELLO01;

    $labels = array('Manual Digest', 'Daily Digest', 'Notifications nouveaux articles', 'Résumé quotidien',
        $LANG_HELLO01['mdigest'], $LANG_HELLO01['ddigest']);
    $escaped = array_map(function ($label) {
        return "'" . DB_escapeString($label) . "'";
    }, array_unique($labels));
    return "(h.kind = 'digest' OR h.email_group IN (" . implode(',', $escaped) . "))";
}

/** Latest confirmed completion, or historical campaign creation when no timestamp exists. */
function HELLO_getLastCompletedDigest()
{
    global $_TABLES;

    // Never use the older queued-at marker or Geeklog's scheduler variable.
    $recorded = (string) DB_getItem($_TABLES['vars'], 'value', "name = 'hello_digest_done'");
    $dt = DateTime::createFromFormat('Y-m-d H:i:s', $recorded);
    if ($dt && $dt->format('Y-m-d H:i:s') === $recorded) {
        return array('date' => $recorded, 'exact' => true);
    }

    $sql = "SELECT h.creation FROM {$_TABLES['hello']} h WHERE "
        . HELLO_digestCampaignPredicate()
        . " AND h.status = 0 AND h.quantity > 0 AND NOT EXISTS (SELECT 1 FROM {$_TABLES['hello_queue']} q WHERE q.hello_id = h.hello_id)"
        . " AND (h.kind <> 'digest' OR (SELECT COUNT(*) FROM {$_TABLES['hello_stats']} st"
        . " WHERE st.hello_id = h.hello_id AND st.sent = 1) >= h.quantity)"
        . " ORDER BY h.creation DESC, h.hello_id DESC LIMIT 1";
    $result = DB_query($sql);
    if ($result && DB_numRows($result) > 0) {
        $row = DB_fetchArray($result);
        $creation = (string) $row['creation'];
        $dt = DateTime::createFromFormat('!YmdHi', $creation);
        if ($dt && $dt->format('YmdHi') === $creation) {
            return array('date' => $dt->format('Y-m-d H:i:s'), 'exact' => false);
        }
    }
    return array('date' => '', 'exact' => false);
}

/** Advance delivery history only after all recipients of a digest have been sent. */
function HELLO_recordCompletedDigest($hello_id)
{
    global $_TABLES;

    $hello_id = (int) $hello_id;
    if ($hello_id <= 0) {
        return;
    }
    $sql = "SELECT h.hello_id FROM {$_TABLES['hello']} h WHERE h.hello_id = $hello_id AND "
        . HELLO_digestCampaignPredicate()
        . " AND h.quantity > 0 AND NOT EXISTS (SELECT 1 FROM {$_TABLES['hello_queue']} q WHERE q.hello_id = h.hello_id)"
        . " AND (SELECT COUNT(*) FROM {$_TABLES['hello_stats']} st WHERE st.hello_id = h.hello_id AND st.sent = 1) >= h.quantity";
    $result = DB_query($sql);
    if ($result && DB_numRows($result) > 0) {
        $sentAt = DB_escapeString(date('Y-m-d H:i:s'));
        DB_query("REPLACE INTO {$_TABLES['vars']} (name, value) VALUES ('hello_digest_done', '$sentAt')");
        DB_query("REPLACE INTO {$_TABLES['vars']} (name, value) VALUES ('hello_last_digest_sent', '$sentAt')");
        DB_query("REPLACE INTO {$_TABLES['vars']} (name, value) VALUES ('lastemailedstories', '$sentAt')");
    }
}

/**
 * Normalize one digest candidate so the admin UI is not tied to Story rows.
 */
function HELLO_normalizeDigestItem($source, $item)
{
    global $_CONF;

    $source = strtolower(trim((string) $source));
    $normalized = array(
        'source' => $source,
        'id' => '',
        'type' => $source,
        'title' => '',
        'url' => '',
        'date' => '',
        'excerpt' => '',
        'image' => '',
        'source_label' => ucfirst($source),
    );

    if ($source === 'stories') {
        $normalized['id'] = isset($item['sid']) ? (string) $item['sid'] : '';
        $normalized['type'] = 'story';
        $normalized['title'] = isset($item['title']) ? (string) $item['title'] : '';
        $normalized['date'] = isset($item['date']) ? (string) $item['date'] : '';
        $normalized['excerpt'] = isset($item['introtext']) ? (string) $item['introtext'] : '';
        if ($normalized['id'] !== '') {
            $normalized['url'] = $_CONF['site_url'] . '/article.php?story='
                . rawurlencode($normalized['id']);
        }
        $normalized['source_label'] = 'Stories';
    }

    return $normalized;
}

/**
 * Return Story candidates in the common digest-item shape.
 */
function HELLO_getStoryDigestCandidates($since, $selected_sids = array())
{
    global $_TABLES;

    $since = trim((string) $since);
    $dt = DateTime::createFromFormat('Y-m-d H:i:s', $since);
    if (!$dt || $dt->format('Y-m-d H:i:s') !== $since) {
        return array();
    }

    $safe_since = DB_escapeString($since);
    $filter = '';
    if (is_array($selected_sids) && !empty($selected_sids)) {
        $safe = array();
        foreach ($selected_sids as $sid) {
            $sid = trim((string) $sid);
            if ($sid !== '') {
                $safe[] = "'" . DB_escapeString($sid) . "'";
            }
        }
        if (!empty($safe)) {
            $filter = ' AND sid IN (' . implode(',', array_unique($safe)) . ')';
        }
    }

    $result = DB_query(
        "SELECT sid, uid, title, date, introtext FROM {$_TABLES['stories']} "
        . "WHERE draft_flag = 0 AND date <= NOW() AND date >= '$safe_since'"
        . $filter
        . " ORDER BY date DESC"
    );

    $items = array();
    while ($row = DB_fetchArray($result)) {
        $items[] = HELLO_normalizeDigestItem('stories', $row);
    }

    return $items;
}

/**
 * Return digest sources that are currently available.
 *
 * Stories is native. Other sources are exposed automatically when an enabled
 * plugin implements plugin_getiteminfo_PLUGIN(), allowing Hello to adopt new
 * providers without plugin-specific SQL or release coupling.
 */
/**
 * Return whether a plugin explicitly exposes a safe content collection.
 */
function HELLO_pluginSupportsContentCollection($plugin)
{
    $plugin = strtolower(trim((string) $plugin));

    // Static Pages is a core compatibility exception: Geeklog exposes
    // plugin_getiteminfo_staticpages('*', ...) but older supported cores do
    // not advertise capabilities using plugin_getcapabilities_staticpages().
    if ($plugin === 'staticpages') {
        return function_exists('plugin_getiteminfo_staticpages');
    }

    $capabilityFunction = 'plugin_getcapabilities_' . $plugin;
    if (!function_exists($capabilityFunction)) {
        return false;
    }

    $definition = call_user_func($capabilityFunction);
    if (!is_array($definition)) {
        return false;
    }

    if (isset($definition['capabilities']) && is_array($definition['capabilities'])) {
        return in_array('content.collection', $definition['capabilities'], true);
    }

    // Compatibility with providers exposing the older boolean shape.
    return !empty($definition['collections']);
}

/**
 * Return editorial digest sources that are currently safe and available.
 */
function HELLO_getAvailableDigestSources()
{
    global $_PLUGINS;

    $sources = array(
        'stories' => 'Stories',
    );

    // Deliberately limited to editorial/public content providers.
    // Store remains deferred until its public product contract is stable.
    // Tickets is transactional/private and is not an editorial digest source.
    $known = array(
        'staticpages' => 'Static Pages',
        'documents' => 'Documents',
        'maps' => 'Maps',
        'videos' => 'Videos',
        'forum' => 'Forum',
        'mediagallery' => 'MediaGallery',
    );

    foreach ($known as $plugin => $label) {
        if (!in_array($plugin, $_PLUGINS, true)
            || !function_exists('plugin_getiteminfo_' . $plugin)
            || !HELLO_pluginSupportsContentCollection($plugin)
        ) {
            continue;
        }

        $sources[$plugin] = $label;
    }

    return $sources;
}

/**
 * Return normalized candidates from a plugin exposing the shared Item Info contract.
 *
 * Collection filtering is performed locally when the provider does not yet
 * implement options such as since/limit/order.
 */
function HELLO_getPluginDigestCandidates($plugin, $since, $uid = 0, $limit = 200)
{
    global $_PLUGINS, $LANG_HELLO01;

    $plugin = strtolower(trim((string) $plugin));
    if ($plugin === '' || !in_array($plugin, $_PLUGINS, true)) {
        return array();
    }

    $dt = DateTime::createFromFormat('Y-m-d H:i:s', $since);
    if (!$dt || $dt->format('Y-m-d H:i:s') !== $since) {
        return array();
    }
    $since_ts = $dt->getTimestamp();

    if (!HELLO_pluginSupportsContentCollection($plugin)) {
        return array();
    }

    // Collection discovery intentionally requests metadata only. Detailed
    // editorial text is fetched for selected items after permission filtering.
    //
    // since / limit / order are advisory optimizations for providers. Older
    // content.collection implementations may ignore one or all of them. Hello
    // therefore enforces date filtering, ordering and the final limit locally.
    $limit = max(1, min(200, (int) $limit));
    $what = 'id,title,url,date-created,date-modified,type,subtype,image';
    $collection_options = array(
        'since' => $since,
        'limit' => $limit,
        'order' => 'modified-desc',
    );

    // MediaGallery 2.0.0 can expose albums and media through the same generic
    // content collection. Older MediaGallery versions safely ignore this
    // advisory option and keep returning media only.
    if ($plugin === 'mediagallery') {
        $collection_options['subtypes'] = array('album', 'media');
        $what .= ',preview_image,mime_type,media_type';
    } elseif ($plugin === 'documents') {
        $collection_options['subtypes'] = array('category', 'document');
    }

    $items = PLG_getItemInfo(
        $plugin,
        '*',
        $what,
        (int) $uid,
        $collection_options
    );

    if (!is_array($items)) {
        return array();
    }

    $retval = array();
    $available_sources = HELLO_getAvailableDigestSources();
    foreach ($items as $item) {
        if (!is_array($item)) {
            continue;
        }

        $date_ts = 0;
        if (!empty($item['date-modified'])) {
            $date_ts = is_numeric($item['date-modified'])
                ? (int) $item['date-modified']
                : (int) strtotime($item['date-modified']);
        }
        if ($date_ts <= 0 && !empty($item['date-created'])) {
            $date_ts = is_numeric($item['date-created'])
                ? (int) $item['date-created']
                : (int) strtotime($item['date-created']);
        }
        if ($date_ts > 0 && $date_ts < $since_ts) {
            continue;
        }

        $normalized = array(
            'source' => $plugin,
            'id' => isset($item['id']) ? (string) $item['id'] : '',
            'type' => isset($item['type']) && $item['type'] !== ''
                ? (string) $item['type']
                : $plugin,
            'subtype' => isset($item['subtype']) ? (string) $item['subtype'] : '',
            'title' => isset($item['title']) ? (string) $item['title'] : '',
            'url' => isset($item['url']) ? (string) $item['url'] : '',
            'date' => $date_ts > 0 ? date('Y-m-d H:i:s', $date_ts) : '',
            'excerpt' => isset($item['excerpt']) ? (string) $item['excerpt'] : '',
            'image' => isset($item['image']) ? (string) $item['image'] : '',
            'source_label' => ucfirst($plugin),
        );

        if ($plugin === 'mediagallery') {
            $normalized['preview_image'] = isset($item['preview_image']) ? (string) $item['preview_image'] : '';
            $normalized['mime_type'] = isset($item['mime_type']) ? (string) $item['mime_type'] : '';
            $normalized['media_type'] = isset($item['media_type']) ? (string) $item['media_type'] : '';
            if ($normalized['title'] === '' || $normalized['title'] === $normalized['id']) {
                $normalized['title'] = $LANG_HELLO01['digest_gallery_untitled'];
                $normalized['untitled'] = true;
            }
        }

        if (isset($available_sources[$plugin])) {
            $normalized['source_label'] = $available_sources[$plugin];
        }
        if ($plugin === 'staticpages') {
            $normalized['type'] = 'staticpage';
        }

        if (in_array($plugin, array('mediagallery', 'documents'), true)
            && $normalized['subtype'] !== ''
        ) {
            $subtypeKey = 'digest_subtype_' . strtolower($normalized['subtype']);
            $subtypeLabel = isset($LANG_HELLO01[$subtypeKey])
                ? $LANG_HELLO01[$subtypeKey]
                : ucfirst($normalized['subtype']);
            $normalized['source_label'] .= ' — ' . $subtypeLabel;
        }

        if ($normalized['id'] !== '' && $normalized['title'] !== '' && $normalized['url'] !== '') {
            $retval[] = $normalized;
        }
    }

    usort($retval, function ($a, $b) {
        return strcmp($b['date'], $a['date']);
    });

    if (count($retval) > $limit) {
        $retval = array_slice($retval, 0, $limit);
    }

    return $retval;
}

/**
 * Return candidates for the currently supported digest sources.
 */
/**
 * Return the editorial excerpt for one provider item.
 *
 * Collection discovery stays metadata-only. Detailed text is requested only
 * after an item has been selected and the owning provider has approved access
 * for the target user.
 */
function HELLO_getStaticPageDigestDescription($id, $uid = 0)
{
    global $_TABLES;

    $id = trim((string) $id);
    $uid = (int) $uid;
    if ($id === '' || empty($_TABLES['staticpage'])) {
        return '';
    }

    $safeId = DB_escapeString($id);
    $sql = "SELECT meta_description FROM {$_TABLES['staticpage']} "
        . "WHERE template_flag=0 AND draft_flag=0 "
        . "AND sp_id='" . $safeId . "'"
        . COM_getPermSQL('AND', $uid)
        . " LIMIT 1";

    $row = DB_fetchArray(DB_query($sql));
    if (!is_array($row) || !isset($row['meta_description'])) {
        return '';
    }

    return trim(stripslashes((string) $row['meta_description']));
}

/**
 * Return detailed editorial fields for one selected provider item.
 *
 * Collection discovery stays metadata-oriented. Detailed description/image
 * values are resolved only after selection and for the target recipient.
 */
/** Resolve an already selected video directly, without rebuilding the discovery catalogue. */
function HELLO_getSelectedVideoDigestItem($id, $since, $uid)
{
    global $_PLUGINS;

    if (!in_array('videos', $_PLUGINS, true) || !function_exists('plugin_getiteminfo_videos')
        || !preg_match('/^[A-Za-z0-9_-]{11}$/D', (string) $id)) {
        return null;
    }

    // Videos' single-item contract checks its cached record and moderation state.
    // Preserve the recipient UID for the provider's access checks.
    $fields = 'id,title,url,date-created,date-modified,type,subtype,image,excerpt';
    $item = PLG_getItemInfo('videos', $id, $fields, (int) $uid);
    if (!is_array($item)) {
        return null;
    }
    // Geeklog providers may return an ordered tuple or associative fields.
    if (array_values($item) === $item) {
        $keys = explode(',', $fields);
        if (count($item) !== count($keys)) {
            return null;
        }
        $item = array_combine($keys, $item);
    }
    if (empty($item['id']) || (string) $item['id'] !== (string) $id
        || empty($item['title']) || empty($item['url'])
        || (isset($item['subtype']) && $item['subtype'] !== 'video')) {
        return null;
    }
    $date = !empty($item['date-modified']) ? $item['date-modified']
        : (isset($item['date-created']) ? $item['date-created'] : '');
    $ts = is_numeric($date) ? (int) $date : strtotime((string) $date);
    if ($ts > 0 && $ts < strtotime($since)) {
        return null;
    }
    return array(
        'source' => 'videos', 'id' => (string) $id, 'type' => 'videos', 'subtype' => 'video',
        'title' => (string) $item['title'], 'url' => (string) $item['url'],
        'date' => $ts > 0 ? date('Y-m-d H:i:s', $ts) : '',
        'excerpt' => isset($item['excerpt']) ? (string) $item['excerpt'] : '',
        'image' => isset($item['image']) ? (string) $item['image'] : '',
        'source_label' => HELLO_digestSourceLabel('videos'),
    );
}

function HELLO_getPluginDigestDetail($plugin, $id, $uid = 0)
{
    global $_PLUGINS;

    $plugin = strtolower(trim((string) $plugin));
    $id = trim((string) $id);

    $detail = array(
        'excerpt' => '',
        'image' => '',
    );

    if ($plugin === 'staticpages') {
        $detail['excerpt'] = HELLO_getStaticPageDigestDescription($id, $uid);
        return $detail;
    }

    if ($plugin === '' || $id === ''
        || !in_array($plugin, $_PLUGINS, true)
        || !function_exists('plugin_getiteminfo_' . $plugin)
    ) {
        return $detail;
    }

    $value = PLG_getItemInfo($plugin, $id, 'excerpt,image', (int) $uid);

    if (is_array($value)) {
        if (isset($value['excerpt']) || isset($value['image'])) {
            if (isset($value['excerpt'])) {
                $detail['excerpt'] = (string) $value['excerpt'];
            }
            if (isset($value['image'])) {
                $detail['image'] = (string) $value['image'];
            }
            return $detail;
        }

        $values = array_values($value);
        if (isset($values[0]) && (is_string($values[0]) || is_numeric($values[0]))) {
            $detail['excerpt'] = (string) $values[0];
        }
        if (isset($values[1]) && (is_string($values[1]) || is_numeric($values[1]))) {
            $detail['image'] = (string) $values[1];
        }
        return $detail;
    }

    if (is_string($value) || is_numeric($value)) {
        $detail['excerpt'] = (string) $value;
    }

    return $detail;
}

function HELLO_getDigestCandidates($sources, $since, $uid = 0, &$failed_sources = null)
{
    if (!is_array($sources) || empty($sources)) {
        $sources = array('stories');
    }

    // Keep the editorial picker concise and balanced. Providers exposing
    // several editorial subtypes (albums/media, categories/documents) may
    // contribute up to five recent candidates per subtype so one high-volume
    // subtype cannot hide the others.
    $per_subtype_limit = 5;
    $items = array();
    $failed_sources = array();

    if (in_array('stories', $sources, true)) {
        $story_items = HELLO_getStoryDigestCandidates($since);
        usort($story_items, function ($a, $b) {
            return strcmp($b['date'], $a['date']);
        });
        $items = array_merge($items, array_slice($story_items, 0, $per_subtype_limit));
    }

    // Keep the failing provider identifiable even if it calls exit() or
    // hits an uncaught fatal error (including a PHP execution timeout).
    $active_source = '';
    register_shutdown_function(function () use (&$active_source) {
        if ($active_source !== '') {
            $last = error_get_last();
            $message = 'Hello digest: source ' . $active_source . ' interrupted content refresh';
            if (is_array($last) && in_array($last['type'], array(E_ERROR, E_PARSE, E_CORE_ERROR, E_COMPILE_ERROR, E_USER_ERROR), true)) {
                $message .= ': ' . $last['message'] . ' in ' . $last['file'] . ':' . $last['line'];
            }
            error_log($message);
            COM_errorLog($message);
        }
    });

    $available = HELLO_getAvailableDigestSources();
    foreach ($sources as $source) {
        if ($source === 'stories' || !isset($available[$source])) {
            continue;
        }

        $active_source = $source;
        try {
            // The picker shows at most five per subtype. Keep headroom for
            // mixed collections without constructing hundreds of URLs.
            $source_items = HELLO_getPluginDigestCandidates($source, $since, $uid, 30);
        } catch (Exception $e) {
            COM_errorLog('Hello digest: source ' . $source . ': ' . $e->getMessage());
            $failed_sources[] = $source;
            continue;
        } catch (Throwable $e) {
            COM_errorLog('Hello digest: source ' . $source . ': ' . $e->getMessage());
            $failed_sources[] = $source;
            continue;
        } finally {
            $active_source = '';
        }
        usort($source_items, function ($a, $b) {
            return strcmp($b['date'], $a['date']);
        });

        $buckets = array();
        foreach ($source_items as $source_item) {
            $bucket = !empty($source_item['subtype'])
                ? (string) $source_item['subtype']
                : 'default';

            if (!isset($buckets[$bucket])) {
                $buckets[$bucket] = array();
            }
            if (count($buckets[$bucket]) < $per_subtype_limit) {
                $buckets[$bucket][] = $source_item;
            }
        }

        foreach ($buckets as $bucket_items) {
            $items = array_merge($items, $bucket_items);
        }
    }

    return $items;
}

/**
 * Localized editorial source names shared by the picker, preview and email.
 */
function HELLO_digestSourceLabel($source)
{
    global $LANG_HELLO01;

    $key = 'digest_source_' . strtolower((string) $source);
    return isset($LANG_HELLO01[$key]) ? $LANG_HELLO01[$key] : ucfirst((string) $source);
}

/**
 * Keep the first occurrence order of sections and the order within each section.
 */
function HELLO_groupDigestItems($items)
{
    global $LANG_HELLO01;

    $groups = array();
    foreach ($items as $item) {
        $source = (string) $item['source'];
        $key = $source;
        $label = HELLO_digestSourceLabel($source);
        // Preserve the editorial distinction between albums/media and categories/documents.
        if (in_array($source, array('mediagallery', 'documents'), true) && !empty($item['subtype'])) {
            $subtype = strtolower((string) $item['subtype']);
            $key .= ':' . $subtype;
            $langKey = 'digest_subtype_' . $subtype;
            $label .= ' — ' . (isset($LANG_HELLO01[$langKey]) ? $LANG_HELLO01[$langKey] : ucfirst($subtype));
        }
        if (!isset($groups[$key])) {
            $groups[$key] = array('label' => $label, 'items' => array());
        }
        $groups[$key]['items'][] = $item;
    }

    return $groups;
}

/** Email-safe section heading, using inline styles for mail clients. */
function HELLO_digestEmailSectionHeading($label)
{
    return '<h2 style="margin:24px 0 0; padding:10px 14px; background-color:#edf2f6; '
        . 'border-left:4px solid #2980b9; color:#2c3e50; font-size:18px; line-height:1.4;">'
        . htmlspecialchars($label, ENT_QUOTES, 'UTF-8') . '</h2>';
}

/** Render MediaGallery independently of the editorial article layout. */
/** Convert provider excerpts to readable plain text before HTML escaping. */
function HELLO_digestPlainExcerpt($text, $source)
{
    $text = (string) $text;
    $text = preg_replace('~<br\s*/?>|</(?:p|div|li|h[1-6])>~i', "\n", $text);
    $text = html_entity_decode(strip_tags($text), ENT_QUOTES, 'UTF-8');
    if ($source === 'documents') {
        // Keep link labels and image descriptions, not Markdown destinations.
        $text = preg_replace('~!?\[([^\]\n]*)\]\([^\n)]*\)~u', '$1', $text);
        $text = preg_replace('~^\s{0,3}(?:#{1,6}\s+|>\s*|[-+*]\s+)~m', '', $text);
        $text = str_replace(array('**', '__', '~~', '`'), '', $text);
        $text = preg_replace('~(?<!\w)([*_])([^\n]+?)\1(?!\w)~u', '$2', $text);
    } elseif ($source === 'forum') {
        $text = preg_replace('~\[(?:/?(?:p|list|ol|ul|li|br|quote))(?:=[^\]]*)?\]~i', "\n", $text);
        $text = str_replace('[*]', "\n• ", $text);
        $text = preg_replace('~\[/?(?:b|i|u|s|strike|url|email|size|color|font|code|img|center|left|right|spoiler)(?:=[^\]]*)?\]~i', '', $text);
        // Providers may truncate the excerpt in the middle of a BBCode tag.
        $text = preg_replace('~\[/?(?:b|i|u|s|p|list|url|quote|color|size)(?:=[^\]]*)?$~i', '', $text);
    }
    $text = preg_replace('~[ \t]+~u', ' ', $text);
    $text = preg_replace('~ *\n(?:[ \t]*\n)* *~u', "\n", $text);
    return trim($text);
}

/** Limit excerpts without splitting a UTF-8 character. */
function HELLO_limitDigestExcerpt($text, $limit = 450)
{
    if (function_exists('mb_strlen') && function_exists('mb_substr')) {
        return mb_strlen($text, 'UTF-8') > $limit
            ? rtrim(mb_substr($text, 0, $limit - 3, 'UTF-8')) . '...' : $text;
    }
    if (preg_match_all('/./us', $text, $characters) > $limit) {
        return rtrim(implode('', array_slice($characters[0], 0, $limit - 3))) . '...';
    }
    return $text;
}

function HELLO_digestGalleryGrid($items)
{
    global $LANG_HELLO01;

    $html = '<div style="text-align:center;font-size:0;padding:12px 0 0;">';
    foreach ($items as $index => $item) {
        $album = isset($item['subtype']) && $item['subtype'] === 'album';
        $video = (!empty($item['mime_type']) && strpos(strtolower($item['mime_type']), 'video/') === 0)
            || (isset($item['media_type']) && (string) $item['media_type'] === '1');
        $label = $album ? $LANG_HELLO01['digest_gallery_album'] : ($video
            ? $LANG_HELLO01['digest_gallery_video'] : $LANG_HELLO01['digest_gallery_media']);
        $title = trim(strip_tags($item['title']));
        if (!empty($item['untitled']) || $title === (string) $item['id']) {
            $title = '';
        }
        $image = !empty($item['preview_image']) ? $item['preview_image'] : $item['image'];
        $url = htmlspecialchars($item['url'], ENT_QUOTES, 'UTF-8');
        // Hybrid two-column layout: Outlook gets cells; other clients wrap on narrow screens.
        if ($index % 2 === 0) {
            $html .= '<!--[if mso]><table role="presentation" width="100%" cellspacing="0" cellpadding="0"><tr><![endif]-->';
        }
        $html .= '<!--[if mso]><td width="50%" valign="top"><![endif]-->'
            . '<div style="display:inline-block;width:100%;max-width:270px;vertical-align:top;text-align:left;">'
            . '<table role="presentation" width="100%" cellspacing="0" cellpadding="0"><tr><td style="padding:8px;">'
            . '<a href="' . $url . '" style="display:block;color:#2c3e50;text-decoration:none;font-size:14px;line-height:1.4;">';
        if ($image !== '') {
            $html .= '<img src="' . htmlspecialchars($image, ENT_QUOTES, 'UTF-8')
                . '" alt="' . htmlspecialchars($title !== '' ? $title : $label, ENT_QUOTES, 'UTF-8')
                . '" width="254" style="display:block;width:100%;max-width:254px;height:auto;border:0;border-radius:4px;" />';
        }
        if ($title !== '') {
            $html .= '<strong style="display:block;margin:8px 0 2px;">'
                . htmlspecialchars($title, ENT_QUOTES, 'UTF-8') . '</strong>';
        }
        if ($video || $album || $title === '') {
            $html .= '<span style="display:block;color:#2980b9;margin-top:6px;">'
                . htmlspecialchars($label, ENT_QUOTES, 'UTF-8') . '</span>';
        }
        $html .= '</a>';
        if (!empty($item['excerpt'])) {
            $html .= '<p style="font-size:13px;color:#555;line-height:1.4;margin:6px 0;">'
                . htmlspecialchars(trim(strip_tags($item['excerpt'])), ENT_QUOTES, 'UTF-8') . '</p>';
        }
        $html .= '</td></tr></table></div><!--[if mso]></td><![endif]-->';
        if ($index % 2 === 1 || $index === count($items) - 1) {
            if ($index % 2 === 0) {
                $html .= '<!--[if mso]><td width="50%"></td><![endif]-->';
            }
            $html .= '<!--[if mso]></tr></table><![endif]-->';
        }
    }
    return $html . '</div>';
}

function HELLO_emailUserTopics($online=true, $test_mode=false, $options=array(), $preview_mode=false, $job=null)
{
    global $_CONF, $_TABLES, $LANG04, $LANG08, $LANG24, $LANG_HELLO01, $_USER, $_HE_CONF;

    if (!is_array($options)) {
        $options = array();
    }

    $live = !$test_mode && !$preview_mode;
    $preparing = $live && is_array($job);
    $domain_selection = $live ? HELLO_domainSelection($options) : array('domain_mode'=>'all','domain_list'=>'');
    if ($domain_selection === false) {
        if ($preparing) { throw new RuntimeException('Invalid digest domain filter'); }
        return COM_showMessageText($LANG_HELLO01['domain_invalid'], 'warning');
    }
    $domain_list = HELLO_parseDomains($domain_selection['domain_list']);
    // Old queued jobs keep their original preference semantics.
    $editorial_mode = !empty($options['editorial']);
    $default_subject = '[' . $_CONF['site_name'] . '] ' . $LANG08[30] . strftime($_CONF['shortdate'], time());
    $subject_text = isset($options['subject']) && trim($options['subject']) !== ''
        ? trim(strip_tags($options['subject']))
        : $default_subject;
    $subject = addslashes($subject_text);

    $intro_text = isset($options['intro']) ? trim($options['intro']) : '';
    $selected_sids = array();
    $selected_items = array();
    $sources = isset($options['sources']) && is_array($options['sources'])
        ? array_values(array_unique($options['sources']))
        : array('stories');

    if (isset($options['selected_items']) && is_array($options['selected_items'])) {
        foreach ($options['selected_items'] as $key) {
            $key = trim((string) $key);
            if (strpos($key, ':') !== false) {
                $selected_items[] = $key;
            }
        }
        $selected_items = array_values(array_unique($selected_items));
    }

    $digest_item_limit = HELLO_getDigestItemLimit();
    if (count($selected_items) > $digest_item_limit) {
        return sprintf($LANG_HELLO01['digest_limit_exceeded'], $digest_item_limit);
    }

    if (isset($options['selected_sids']) && is_array($options['selected_sids'])) {
        foreach ($options['selected_sids'] as $sid) {
            $sid = trim((string) $sid);
            if ($sid !== '') {
                $selected_sids[] = $sid;
            }
        }
        $selected_sids = array_values(array_unique($selected_sids));
    }
    
    if ($test_mode && !$preview_mode) {
        $subject = '[TEST] ' . $subject;
        HELLO_resetTestTracking((int) $_USER['uid'], 'digest');
    }
 
    $authors = array();
    $nrows = 0;
    $nsrows = 0;
    $successes = 0;
    $failures = 0;
 
    // Get users who want stories emailed to them and are subscribed
    if ($test_mode || $preview_mode) {
        // Test and preview use the currently logged-in user
        $usersql = "SELECT DISTINCT uid AS uuid, username, fullname, email, '' AS etids FROM {$_TABLES['users']} WHERE uid = {$_USER['uid']}";
    } else {
        $prefs_table = isset($_TABLES['user_attributes']) ? $_TABLES['user_attributes'] : $_TABLES['userprefs'];
        
        $has_etids = false;
        $check_res = DB_query("SHOW COLUMNS FROM {$prefs_table} LIKE 'etids'", 1);
        if ($check_res && DB_numRows($check_res) > 0) {
            $has_etids = true;
        }

        $etids_select = $has_etids ? ", etids" : ", '' AS etids";

        $cursor = $preparing ? (int) $job['cursor'] : 0;
        $usersql = "SELECT DISTINCT {$_TABLES['users']}.uid AS uuid, username, fullname, email{$etids_select} "
            . "FROM {$_TABLES['users']}, {$prefs_table} "
            . "WHERE {$_TABLES['users']}.uid > 1 AND {$_TABLES['users']}.status = 3 AND {$_TABLES['users']}.email <> '' "
            . "AND {$prefs_table}.uid = {$_TABLES['users']}.uid "
            . "AND emailfromadmin = 1 "
            . "AND NOT EXISTS (SELECT 1 FROM {$_TABLES['hello_subscriptions']} hs "
            . "WHERE hs.uid = {$_TABLES['users']}.uid AND hs.scope = 'digest' AND hs.subscribed = 0) "
            . "AND {$_TABLES['users']}.uid > $cursor "
            . "ORDER BY {$_TABLES['users']}.uid"
            . ($preparing ? " LIMIT 20" : " LIMIT 0");
    }
 
    if (!$live || $preparing) {
        $users = DB_query($usersql, 1);
        if (!$users) {
            throw new RuntimeException('Unable to load digest recipients');
        }
        $nrows = DB_numRows($users);
    }
 
    $lastrun = '';
    if (isset($options['since']) && trim($options['since']) !== '') {
        $candidate_since = trim($options['since']);
        $dt = DateTime::createFromFormat('Y-m-d H:i:s', $candidate_since);
        if ($dt && $dt->format('Y-m-d H:i:s') === $candidate_since) {
            $lastrun = $candidate_since;
        }
    }
    if ($lastrun === '') {
        $lastrun = HELLO_getDigestBoundary();
    }

    $safe_lastrun = DB_escapeString($lastrun);
    $selected_filter = '';
    if (!empty($selected_items)) {
        foreach ($selected_items as $selected_key) {
            if (strpos($selected_key, 'stories:') === 0) {
                $selected_sids[] = substr($selected_key, 8);
            }
        }
        $selected_sids = array_values(array_unique($selected_sids));
    }

    if (!empty($selected_items) && empty($selected_sids)) {
        // An explicit selection containing only plugin items must not add articles.
        $selected_filter = ' AND 1=0';
    } elseif (!empty($selected_sids)) {
        $safe_sids = array();
        foreach ($selected_sids as $sid) {
            $safe_sids[] = "'" . DB_escapeString($sid) . "'";
        }
        $selected_filter = ' AND sid IN (' . implode(',', $safe_sids) . ')';
    }

    $promotions = array();
    if ($editorial_mode && !empty($options['promote_private']) && in_array('stories',$sources,true) && $selected_sids) {
        if ($preparing) {
            $promotions = isset($options['approved_promotions']) && is_array($options['approved_promotions']) ? $options['approved_promotions'] : array();
        } elseif ($live) {
            $promotions = HELLO_digestApprovedPromotions($selected_sids,$lastrun,(int)$_USER['uid']);
            $options['approved_promotions'] = $promotions;
        }
    }
    $sql = "SELECT sid FROM {$_TABLES['stories']} "
        . "WHERE draft_flag = 0 AND date <= NOW() AND date >= '$safe_lastrun'"
        . $selected_filter;
    $result = DB_query($sql);
    $count = DB_numRows($result);
    if ($preparing && $promotions) {
        // Never advertise a selected article that has since been removed or unpublished.
        $published = array();
        for ($i=0;$i<$count;$i++) { $row=DB_fetchArray($result); $published[$row['sid']]=true; }
        $promotions = array_intersect_key($promotions,$published);
    }
	
	//record hello
	$creation = date ('YmdHi', time ());
	($online) ? $email_group = $LANG_HELLO01['mdigest'] : $email_group = $LANG_HELLO01['ddigest'];
	
	//Qty will be fixe later
	$quantity = 0;

	$selected_count = !empty($selected_items) ? count($selected_items) : $count;
    $content_summary = sprintf($LANG_HELLO01['num_items_digest'], $selected_count)
        . ' | since: ' . $lastrun;
    if ($intro_text !== '') {
        $content_summary .= ' | intro: ' . $intro_text;
    }
    $content = addslashes($content_summary);
	
    if ($live && !$preparing) {
        // Persist the approved selection and let queue maintenance prepare it incrementally.
        $options['since'] = $lastrun;
        if (!HELLO_ensureEditorialColumns()) {
            return COM_showMessageText($LANG_HELLO01['digest_prepare_error'], 'error');
        }
        // Render the administrator's approved selection, not the first recipient.
        $editorial = HELLO_safeDigestPreview(HELLO_emailUserTopics(false, false, $options, true));
        $selection = json_encode(array('since'=>$lastrun,'sources'=>$sources,
            'selected_items'=>$selected_items,'selected_sids'=>$selected_sids,'editorial'=>$editorial_mode,'promotions'=>$promotions),JSON_UNESCAPED_UNICODE);
        if ($selection === false) {
            return COM_showMessageText($LANG_HELLO01['digest_prepare_error'], 'error');
        }
        $editorial = DB_escapeString($editorial);
        $selection = DB_escapeString($selection);
        $payload = json_encode(array('options' => $options, 'cursor' => 0, 'summary' => $content_summary), JSON_UNESCAPED_UNICODE);
        if ($payload === false) {
            return COM_showMessageText($LANG_HELLO01['digest_prepare_error'], 'error');
        }
        $payload = DB_escapeString($payload);
        $safeSubject = DB_escapeString($subject_text);
        $safeGroup = DB_escapeString($email_group);
        $sql = "INSERT INTO {$_TABLES['hello']} (subject, creation, email_group, quantity, content, kind, status, digest_editorial, digest_selection)"
            . " VALUES ('$safeSubject', '$creation', '$safeGroup', 0, '$payload', 'digest', 2, '$editorial', '$selection')";
        if (!DB_query($sql, 1)) {
            COM_errorLog('Hello digest: unable to create preparation job');
            return COM_showMessageText($LANG_HELLO01['digest_prepare_error'], 'error');
        }
        if ($online) {
            echo COM_refresh($_CONF['site_admin_url'] . '/plugins/hello/read_email.php?msg=digest_queued');
            exit;
        }
        return $LANG_HELLO01['digest_preparing'];
    }
    $new_hello_id = $preparing ? (int) $job['id'] : 0;
    if ($preparing) {
        $creation = $job['creation'];
    }

    // For each user, pull the stories they want and email it to them
	$successes = 0;
    $failures = 0;
	
	// Loop users
	for( $x = 1; $x <= $nrows; $x++ )
    {
        $U = DB_fetchArray($users);
        if ($live && !HELLO_domainAllowed($U['email'], $domain_selection['domain_mode'], $domain_list)) {
            continue;
        }
        if ($preparing) {
            $recipient = (int) $U['uuid'];
            // A retry after an interrupted request must not duplicate an already built message.
            if ((int) DB_getItem($_TABLES['hello_queue'], 'COUNT(*)',
                "hello_id = $new_hello_id AND uid = $recipient") > 0) {
                continue;
            }
        }
		
		//No email for this user
		if (!$preview_mode && $U['email'] == '') {
		    $failures = $failures + 1;
			continue;
		}
 
        $stories = false;
        $nsrows = 0;

        // Resolve non-Story items independently for this recipient so the
        // owning plugin remains authoritative for permissions.
        $extra_items = array();
        $source_candidates = array();
        if (!empty($selected_items)) {
            foreach ($selected_items as $selected_key) {
                if (strpos($selected_key, 'stories:') === 0) {
                    continue;
                }
                list($selected_source, $selected_id) = explode(':', $selected_key, 2);
                if ($selected_source === 'videos') {
                    $candidate = HELLO_getSelectedVideoDigestItem($selected_id, $lastrun, (int) $U['uuid']);
                    if ($candidate !== null) {
                        $extra_items[] = $candidate;
                    }
                    continue;
                }
                if (!isset($source_candidates[$selected_source])) {
                    $source_candidates[$selected_source] = HELLO_getPluginDigestCandidates(
                        $selected_source, $lastrun, (int) $U['uuid']
                    );
                }
                $candidates = $source_candidates[$selected_source];
                foreach ($candidates as $candidate) {
                    if ((string) $candidate['id'] === (string) $selected_id) {
                        $detail = HELLO_getPluginDigestDetail(
                            $selected_source,
                            $selected_id,
                            (int) $U['uuid']
                        );
                        $candidate['excerpt'] = isset($detail['excerpt'])
                            ? (string) $detail['excerpt']
                            : '';
                        if (!empty($detail['image'])) {
                            $candidate['image'] = (string) $detail['image'];
                        }
                        $extra_items[] = $candidate;
                        break;
                    }
                }
            }
        }

        // Story topic preferences apply only to Stories. They must never
        // suppress Static Pages or other generic digest sources.
        $story_opt_out = isset($U['etids']) && trim($U['etids']) === '-';
        if (in_array('stories', $sources, true) && !$story_opt_out) {
            $storysql = array();
            $storysql['mysql'] = "SELECT DISTINCT sid,uid,date AS day,title,introtext,bodytext,postmode";

            $commonsql = " FROM {$_TABLES['stories']} s, {$_TABLES['topic_assignments']} ta
                WHERE draft_flag = 0 AND date <= NOW() AND date >= '$safe_lastrun'
                AND ta.type = 'article' AND ta.id = sid";
            if ($selected_filter !== '') {
                $commonsql .= str_replace('sid IN', 's.sid IN', $selected_filter);
            }

            $topic_access = HELLO_digestStoryTopics((int)$U['uuid'], $U['etids'], $editorial_mode);
            $TIDS = $topic_access['preferred'];

            if (!empty($TIDS)) {
                $commonsql .= " AND (ta.tid IN ('" . implode("','", array_map('DB_escapeString', $TIDS)) . "'))";
                $commonsql .= COM_getPermSQL('AND', $U['uuid'], 2, 's');
                $commonsql .= ' ORDER BY date DESC';
                $storysql['mysql'] .= $commonsql;
                $stories = DB_query($storysql);
                $nsrows = DB_numRows($stories);
            }
        }

        $teasers = (!$story_opt_out && in_array('stories',$sources,true)) ? $promotions : array();
        if ($nsrows === 0 && empty($extra_items) && empty($teasers)) {
            continue;
        }
        
        $display_name = !empty($U['fullname']) ? $U['fullname'] : $U['username'];
        
        $mailtext = '<!DOCTYPE html><html><body style="margin:0; padding:0; background-color:#f4f4f4;">';
        $mailtext .= '<div style="background-color:#f4f4f4; padding:20px; font-family: sans-serif;">';
        $mailtext .= '<div style="max-width:600px; margin:0 auto; background-color:#ffffff; border-radius:8px; overflow:hidden; box-shadow:0 2px 5px rgba(0,0,0,0.1);">';
        
        // Header
        $mailtext .= '<div style="background-color:#2c3e50; padding:25px 20px; text-align:center; color:#ffffff;">';
        $mailtext .= '<h1 style="margin:0; font-size:28px; letter-spacing:1px;">' . $_CONF['site_name'] . '</h1>';
        $mailtext .= '</div>';
        
        // Body
        $mailtext .= '<div style="padding:30px; color:#333333; line-height:1.6;">';
        
        // The administrator's editorial introduction replaces the generic
        // digest greeting. The neutral fallback is used only when no
        // introduction was provided.
        if ($intro_text !== '') {
            $mailtext .= '<div style="font-size:15px; color:#444; margin:0 0 22px 0;">'
                . nl2br(htmlspecialchars($intro_text, ENT_QUOTES, 'UTF-8'))
                . '</div>';
        } elseif ($editorial_mode) {
            $mailtext .= '<p style="font-size:15px; color:#555;">' . sprintf($LANG_HELLO01['digest_editorial_intro'], htmlspecialchars($_CONF['site_name'],ENT_QUOTES,'UTF-8')) . '</p>';
        } else {
            $mailtext .= '<p style="font-size:15px; color:#555;">'
                . sprintf(
                    $LANG_HELLO01['digest_intro_email'],
                    '<strong>' . HELLO_undoSpecialChars(stripslashes($display_name)) . '</strong>',
                    '<strong>' . $_CONF['site_name'] . '</strong>'
                )
                . '</p>';
        }
  
        if ($nsrows > 0 || $teasers) {
            $mailtext .= HELLO_digestEmailSectionHeading(HELLO_digestSourceLabel('stories'));
        }

        //For each story
		for( $y = 0; $y < $nsrows; $y++ )
        {
            // Loop through stories building the requested email message
            $S = DB_fetchArray( $stories );
            unset($teasers[$S['sid']]);
 
            $mailtext .= '<div style="border-bottom: 1px solid #eeeeee; padding: 20px 0;">';
			
            // Title
            $story_url = $_CONF['site_url'] . '/article.php?story=' . rawurlencode($S['sid']);

            // Keep exactly one promotional link per article in digests.
            // The title is plain text; only the final read-article CTA links.
            $mailtext .= '<h3 style="margin: 0 0 5px 0; font-size: 20px;">'
                . HELLO_undoSpecialChars(stripslashes($S['title'])) . '</h3>';
			
			// date & author
			$storyauthor = '';
            if( $_CONF['contributedbyline'] == 1 )
            {
                if( empty( $authors[$S['uid']] ))
                {
                    $storyauthor = COM_getDisplayName ($S['uid']);
                    $authors[$S['uid']] = $storyauthor;
                }
                else
                {
                    $storyauthor = $authors[$S['uid']];
                }
            }
            $auth_text = $storyauthor ? ' - ' . $storyauthor : '';
            $mailtext .= '<p style="margin: 0 0 15px 0; font-size: 12px; color: #7f8c8d;">' . strftime( $_CONF['date'], strtotime( $S['day' ])) . $auth_text . '</p>';
			
            // Content
			if( $_CONF['emailstorieslength'] > 0 )
            {
                if($S['postmode']==='wikitext'){
                    $storytext = HELLO_undoSpecialChars( strip_tags( COM_renderWikiText ( stripslashes( $S['introtext'] ))));
                } else {
                    $storytext = stripslashes($S['introtext']);
                }
 
                if( $_CONF['emailstorieslength'] > 1 )
                {
                    $storytext .= "<br /><br />" . stripslashes($S['bodytext']);
                }
                
                // Keep relative images usable in email, but remove every
                // hyperlink from the excerpt/body. Visible text and nested
                // content remain unchanged.
                $site_url = rtrim($_CONF['site_url'], '/');
                $storytext = preg_replace('/src="\/([^\"]*)"/i', 'src="' . $site_url . '/$1"', $storytext);
                $storytext = preg_replace('/<a\b[^>]*>/i', '', $storytext);
                $storytext = preg_replace('/<\/a\s*>/i', '', $storytext);
                $storytext = HELLO_emailSafeImages($storytext);
 
                $mailtext .= '<div style="font-size:14px; margin-bottom:15px;">' . $storytext . '</div>';
            }
 
            $mailtext .= '<div><a href="' . $story_url . '" style="display:inline-block; padding:8px 15px; background-color:#2980b9; color:#ffffff; text-decoration:none; border-radius:4px; font-size:13px;">' . $LANG_HELLO01['read_article'] . stripslashes($S['title']) . '</a></div>';
            $mailtext .= '</div>';
        }
        
        // Only approved, frozen titles and generic copy for inaccessible articles.
        foreach ($teasers as $sid => $title) {
            if (in_array((string)$sid,$selected_sids,true)) { $mailtext .= HELLO_digestPromotionCard($sid,$title); }
        }
        foreach (HELLO_groupDigestItems($extra_items) as $group) {
            $mailtext .= HELLO_digestEmailSectionHeading($group['label']);
            if ($group['items'][0]['source'] === 'mediagallery') {
                $mailtext .= HELLO_digestGalleryGrid($group['items']);
                continue;
            }
            foreach ($group['items'] as $item) {
                $mailtext .= '<div style="border-bottom:1px solid #eeeeee; padding:20px 0;">';
                $mailtext .= '<h3 style="margin:5px 0 8px 0; font-size:20px;">'
                    . htmlspecialchars($item['title'], ENT_QUOTES, 'UTF-8') . '</h3>';
                if (!empty($item['image'])) {
                    $mailtext .= '<div style="margin:12px 0 14px 0;">'
                        . '<img src="' . htmlspecialchars($item['image'], ENT_QUOTES, 'UTF-8')
                        . '" alt="" style="display:block; max-width:100%; height:auto; border:0;" />'
                        . '</div>';
                }
                if ($item['date'] !== '') {
                    $mailtext .= '<p style="margin:0 0 12px 0; font-size:12px; color:#7f8c8d;">'
                        . htmlspecialchars($item['date'], ENT_QUOTES, 'UTF-8') . '</p>';
                }
                if ($item['excerpt'] !== '') {
                    $excerpt = HELLO_limitDigestExcerpt(HELLO_digestPlainExcerpt($item['excerpt'], $item['source']));
                    $mailtext .= '<p style="font-size:14px; margin-bottom:15px;">'
                        . nl2br(htmlspecialchars($excerpt, ENT_QUOTES, 'UTF-8')) . '</p>';
                }
                $mailtext .= '<div><a href="' . htmlspecialchars($item['url'], ENT_QUOTES, 'UTF-8')
                    . '" style="display:inline-block; padding:8px 15px; background-color:#2980b9; color:#ffffff; text-decoration:none; border-radius:4px; font-size:13px;">'
                    . htmlspecialchars($LANG_HELLO01['read_content'], ENT_QUOTES, 'UTF-8') . '</a></div>';
                $mailtext .= '</div>';
            }
        }

        $mailtext .= '</div>'; // Close body padding div
 
        $mailto = addslashes($U['email']);
 
        if ($_CONF['site_mail'] !== $_CONF['noreply_mail']) {
            $mailfrom = $_CONF['site_mail']; // Force site_mail as sender to avoid No-Reply
            // $mailtext .= LB . LB . (isset($LANG04[159]) ? $LANG04[159] : '');
        } else {
            $mailfrom = $_CONF['site_mail'];
        }
		
        $explication = '<div style="background-color:#f9f9f9; padding:20px; text-align:center; font-size:12px; color:#95a5a6; border-top:1px solid #eeeeee;">';
        $explication .= sprintf($LANG_HELLO01['why_email'], $_CONF['site_name']);

        if ($preview_mode) {
            // Match the normal email footer visually, without an unsubscribe capability.
            $explication .= ' &bull; ';
            $maillink = '<a style="color: #777; text-decoration: underline;">'
                . $LANG_HELLO01['unsubscribe'] . '</a></div></div></div></body></html>';
            return HELLO_prepareHtmlForEmail($mailtext . $explication . $maillink);
        } elseif ($test_mode) {
            // Provide a safe, active unsubscribe simulation for administrators.
            // test=1 is handled end-to-end by unsubscribe.php and never writes
            // subscriber preferences or unsubscribe statistics.
            $explication .= '<br><strong>' . $LANG_HELLO01['test_email_footer'] . '</strong><br>';
            $maillink = HELLO_unsubscribeLink($U['uuid'], $U['email'], 0, true, 'digest');
            $maillink = str_replace('</td></tr></table>', '</div></div></div></body></html>', $maillink);
        } else {
            $explication .= ' &bull; ';
            $maillink = HELLO_unsubscribeLink($U['uuid'], $U['email'], $new_hello_id, false, 'digest');
            $maillink = str_replace('</td></tr></table>', '</div></div></div></body></html>', $maillink);
        }

        $tracking_pixel = '';
        if (!isset($_HE_CONF['track_opens']) || (bool) $_HE_CONF['track_opens']) {
            if ($test_mode) {
                $tracking_pixel = '<img src="' . $_CONF['site_url'] . '/hello/track.php?h=0&amp;u='
                    . $U['uuid'] . '&amp;test=1&amp;k=digest" width="1" height="1" alt="" style="display:none;" />';
            } else {
                $tracking_pixel = '<img src="' . $_CONF['site_url'] . '/hello/track.php?h=' . $new_hello_id
                    . '&amp;u=' . $U['uuid'] . '" width="1" height="1" alt="" style="display:none;" />';
            }
        }
        $uid = (int) $U['uuid'];
        
        if (!$test_mode && !$preview_mode) {
		    //Record in the hello queue
            $mailtext = DB_escapeString($mailtext . $explication . $maillink . $tracking_pixel);
            $mailfrom = DB_escapeString($mailfrom);
            $mailto = DB_escapeString($U['email']);
            $subject = DB_escapeString($subject_text);
            
		    $sql_ajout_hello = "INSERT INTO {$_TABLES['hello_queue']} (expediteur, destinataire, creation, hello_id, subject, content, priority, uid) VALUES ('$mailfrom', '$mailto', '$creation', '$new_hello_id', '$subject', '$mailtext', '0', '$uid')";
		
		    if (DB_query($sql_ajout_hello, 1)) {
			    $successes = $successes + 1;
		    } else {
                throw new RuntimeException('Unable to queue digest recipient UID ' . $uid);
		    }
        } else {
            // Send directly for tests without queuing, but exercise the same
            // click and open endpoints in an isolated test namespace.
            $mailtext_direct = $mailtext . $explication . $maillink . $tracking_pixel;
            $track_clicks = !isset($_HE_CONF['track_clicks']) || (bool) $_HE_CONF['track_clicks'];
            if ($track_clicks) {
                $mailtext_direct = HELLO_rewriteTrackedLinks($mailtext_direct, 0, $uid, true, 'digest');
            }
            $mailtext_direct = HELLO_prepareHtmlForEmail($mailtext_direct);
            $real_subject = stripslashes($subject);
            $real_mailto = $U['email'];
            
            if (isset($options['test_address']) && $options['test_address'] !== '') {
                $real_mailto = $options['test_address'];
            }
            if (HELLO_mail($real_mailto, $real_subject, $mailtext_direct, $mailfrom, true, 3,
                HELLO_testUnsubscribeHeaders($uid, $U['email'], 'digest'))) {
                $successes = $successes + 1;
            } else {
                $failures = $failures + 1;
            }
        }
    }
	
    if ($preview_mode) {
        return '';
    }

	$retval = '';
	
	if ($successes >= 0) {
        if ($test_mode) {
            $retval .= '<br><br><strong style="color:red;">'
                . sprintf(
                    $LANG_HELLO01['digest_test_summary'],
                    $successes,
                    $nrows,
                    $nsrows,
                    $failures
                )
                . '</strong><br><br>';
        } else {
            $retval .= $successes . ' ' . $LANG_HELLO01['email_schedule'];
        }
	} 
	if ($failures > 0) {
	    $retval .= sprintf($LANG_HELLO01['send_failures'], $failures);
	}
	
    if ($preparing) {
        // Advance only after every recipient in this batch was handled.
        return array('cursor' => $nrows > 0 ? (int) $U['uuid'] : (int) $job['cursor'],
            'done' => $nrows < 20);
    }
    return $retval;
}

/**
 * Return Hello subscription state for one scope.
 *
 * No explicit row means subscribed, preserving existing installations.
 */
function HELLO_isSubscribed($uid, $scope)
{
    global $_TABLES;

    $uid = (int) $uid;
    $scope = ($scope === 'digest') ? 'digest' : 'campaign';

    if ($uid <= 1) {
        return false;
    }

    $safe_scope = DB_escapeString($scope);
    $value = DB_getItem(
        $_TABLES['hello_subscriptions'],
        'subscribed',
        "uid = $uid AND scope = '$safe_scope'"
    );

    return ($value === '' || $value === null) ? true : ((int) $value === 1);
}

/**
 * Persist current subscription state and append an auditable event.
 */
function HELLO_setSubscription($uid, $scope, $subscribed, $source, $hello_id = 0, $details = '')
{
    global $_TABLES;

    $uid = (int) $uid;
    $hello_id = (int) $hello_id;
    $scope = ($scope === 'digest') ? 'digest' : 'campaign';
    $subscribed = $subscribed ? 1 : 0;

    if ($uid <= 1) {
        return false;
    }

    $safe_scope = DB_escapeString($scope);
    $safe_source = DB_escapeString(substr((string) $source, 0, 32));
    $safe_details = DB_escapeString(substr((string) $details, 0, 255));
    $now = date('Y-m-d H:i:s');

    DB_query(
        "REPLACE INTO {$_TABLES['hello_subscriptions']} "
        . "(uid, scope, subscribed, updated_at) "
        . "VALUES ($uid, '$safe_scope', $subscribed, '$now')"
    );

    if (DB_error()) {
        return false;
    }

    $action = $subscribed ? 'subscribe' : 'unsubscribe';
    DB_query(
        "INSERT INTO {$_TABLES['hello_subscription_events']} "
        . "(uid, scope, action, source, hello_id, details, created_at) "
        . "VALUES ($uid, '$safe_scope', '$action', '$safe_source', $hello_id, '$safe_details', '$now')"
    );

    return !DB_error();
}

// Return unsubscribe link for specific user
function HELLO_unsubscribeLink($uid, $email, $hello_id = 0, $test_mode = false, $scope = 'campaign')
{
    global $_CONF, $LANG_HELLO01;

    $hash = HELLO_unsubscribeHash($email, $test_mode);
    $uid = (int) $uid;
    $hello_id = (int) $hello_id;
    $scope = ($scope === 'digest') ? 'digest' : 'campaign';

    $url = $_CONF['site_url'] . '/hello/unsubscribe.php?h=' . $hash
        . '&amp;u=' . $uid . '&amp;hid=' . $hello_id
        . '&amp;scope=' . $scope;
    $label = $LANG_HELLO01['unsubscribe'];

    if ($test_mode) {
        $url .= '&amp;test=1';
        $label = isset($LANG_HELLO01['unsubscribe_test'])
            ? $LANG_HELLO01['unsubscribe_test']
            : $LANG_HELLO01['unsubscribe'] . ' (Test)';
    }

    $maillink = '<a href="' . $url
        . '" style="color: #777; text-decoration: underline;">' . $label . '</a>';
    $maillink .= '</td></tr></table>';

    return $maillink;
}

// Scheduled task: 2.3.0 never sends a digest automatically by default.
// Future automatic digest delivery must be a dedicated opt-in configuration
// and must reuse the same approval/delivery pipeline.
function plugin_runScheduledTask_hello()
{
    return;
}

// Hello CRON every 2 minutes (120 seconds)
/*
global $_PLUGINS;

if (in_array('hello', $_PLUGINS)) {

	$last_run = DB_getItem($_TABLES['vars'],'value',"name='last_hello_run'");

	if($last_run == '') {
		//set default value
		$next_run = time() - (120) ;
		DB_query("INSERT INTO {$_TABLES['vars']} SET name = 'last_hello_run', value = '$next_run'");
		$last_run = $next_run;
	}
	// every 120 secondes
	if ($last_run + 120 <= time()) {
		DB_query("UPDATE {$_TABLES['vars']} SET value=UNIX_TIMESTAMP() WHERE name='last_hello_run'");
		HELLO_send_hello ();
	}
}
*/
function plugin_check_hello()
{
    global $_TABLES, $_HE_CONF;

    // Browser-triggered queue processing is opt-in. CLI cron remains the recommended path.
    $auto = isset($_HE_CONF['enable_auto_cron']) ? (bool) $_HE_CONF['enable_auto_cron'] : false;

    if ($auto) {
        $last_run = DB_getItem($_TABLES['vars'], 'value', "name='hello_last_cron'");
        // Only run every 2 minutes maximum
        if (empty($last_run) || $last_run < time() - 120) {
            DB_query("REPLACE INTO {$_TABLES['vars']} (name, value) VALUES ('hello_last_cron', '" . time() . "')");
            HELLO_send_hello();
        }
    }
}

/**
 * Send through Geeklog's mail layer while retaining the campaign sender.
 * COM_mail() can replace the sender and append a notice.
 */
function HELLO_mail($to, $subject, $message, $from = '', $html = false, $priority = 0, $optional = null) {
    global $_CONF;
    
    // Extract raw email if format is "Name <email@domain.com>"
    if (is_string($to) && preg_match('/<\s*([^>]+)\s*>$/', trim($to), $matches)) {
        $to = $matches[1];
    }
    if (is_string($from) && preg_match('/<\s*([^>]+)\s*>$/', trim($from), $matches)) {
        $from = $matches[1];
    }

    $to = trim($to);
    $from = trim($from);
    if (empty($from)) {
        $from = $_CONF['site_mail'];
    }

    if (HELLO_domainSuspended($to)) {
        return null; // No transport attempt.
    }
    if (!COM_isEmail($to)) {
        return false;
    }

    // Geeklog's mail layer uses a locale-sensitive byte-level control
    // character filter. In locales such as fr_FR (ISO-8859-1), it can
    // remove UTF-8 continuation bytes from e.g. emoji and accented letters.
    // Use the C locale for the duration of the send to retain UTF-8 bytes
    // while keeping the core's CR/LF and ASCII control-character protection.
    $previous_ctype = setlocale(LC_CTYPE, 0);
    $had_mail_charset = array_key_exists('mail_charset', $_CONF);
    $previous_mail_charset = $had_mail_charset ? $_CONF['mail_charset'] : null;
    try {
        setlocale(LC_CTYPE, 'C');

        // Hello receives UTF-8 text on UTF-8 sites; the MIME charset must
        // describe those bytes, including four-byte characters such as emoji.
        // Preserve the configured charset on historical non-UTF-8 sites.
        $site_charset = strtolower(str_replace('-', '', COM_getCharset()));
        if ($site_charset === 'utf8') {
            $_CONF['mail_charset'] = 'UTF-8';
        }

        $body = $html ? array($message, HELLO_tagToPlain($message)) : $message;
        return \Geeklog\Mail::send($to, $subject, $body, $from, $html, $priority, $optional);
    } finally {
        if ($previous_ctype !== false) {
            setlocale(LC_CTYPE, $previous_ctype);
        }
        if ($had_mail_charset) {
            $_CONF['mail_charset'] = $previous_mail_charset;
        } else {
            unset($_CONF['mail_charset']);
        }
    }
}

?>
