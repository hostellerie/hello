<?php

/* Reminder: always indent with 4 spaces (no tabs). */
// +---------------------------------------------------------------------------+
// | hello Plugin 2.3.1                                                        |
// +---------------------------------------------------------------------------+
// | cron.php
// |                                                                           |
// | Geeklog hello plugin file                                                 |
// +---------------------------------------------------------------------------+
// | Copyright (C) 2016-2026 by the following authors:                         |
// |                                                                           |
// | Authors: ::Ben - ben AT geeklog DOT fr                                    |
// +---------------------------------------------------------------------------+
// | Created with the Geeklog Plugin Toolkit.                                  |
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

/**
* @package hello
*/
// This maintenance endpoint is intentionally CLI-only.
if (php_sapi_name() !== 'cli') {
    die("This script can only be run from the command line.\n");
}

// ----------------------------------------------------------------------------
// GEEKLOG CLI CONFIGURATION
// Since CLI doesn't provide a domain name, Geeklog may return "Domaine non configuré".
// You should pass the domain name as an argument when calling the script:
// php cron.php www.yourdomain.com
// ----------------------------------------------------------------------------
if (isset($argv[1])) {
    $_SERVER['HTTP_HOST'] = $argv[1];
} elseif (!isset($_SERVER['HTTP_HOST'])) {
    // Fallback if not provided, though it might fail in multisite
    $_SERVER['HTTP_HOST'] = 'localhost';
}

// Geeklog 2.2.2 assumes HTTP request variables during bootstrap.
// CLI has no browser request; provide defaults without overriding supplied values.
$cliDefaults = array(
    'HTTP_USER_AGENT' => 'Geeklog CLI',
    'REQUEST_URI' => '/',
    'REQUEST_METHOD' => 'GET',
    'SERVER_NAME' => $_SERVER['HTTP_HOST'],
    'SERVER_PORT' => '443',
    'REMOTE_ADDR' => '127.0.0.1',
    'HTTPS' => 'on',
);
foreach ($cliDefaults as $key => $value) {
    if (!isset($_SERVER[$key])) {
        $_SERVER[$key] = $value;
    }
}

// ----------------------------------------------------------------------------
// EDIT THIS PATH TO POINT TO YOUR GEEKLOG public_html/lib-common.php FILE
// ----------------------------------------------------------------------------
$path_to_lib_common = dirname(__FILE__) . '/../../public_html/lib-common.php';

if (!file_exists($path_to_lib_common)) {
    die("Error: Could not find lib-common.php at {$path_to_lib_common}. Please edit plugins/hello/cron.php and set the correct path.");
}

require_once $path_to_lib_common;

if (!in_array('hello', $_PLUGINS)) {
    die("Error: Hello plugin is not enabled.\n");
}

echo "Starting Hello plugin email queue processing...\n";

// Run the email sending function
HELLO_send_hello();

echo "Finished processing email queue.\n";
?>