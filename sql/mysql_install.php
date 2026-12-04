<?php

/**
* @package hello
*/
/* Reminder: always indent with 4 spaces (no tabs). */
// +---------------------------------------------------------------------------+
// | hello Plugin 2.3.0                                                        |
// +---------------------------------------------------------------------------+
// | Installation SQL                                                          |
// +---------------------------------------------------------------------------+
// | Copyright (C) 2016-2026 by the following authors:                         |
// |                                                                           |
// | Authors: Tony Bibbs        - tony AT tonybibbs DOT com                    |
// |          Mark Limburg      - mlimburg AT users DOT sourceforge DOT net    |
// |          Jason Whittenburg - jwhitten AT securitygeeks DOT com            |
// |          Dirk Haun         - dirk AT haun-online DOT de                   |
// |          Trinity Bays      - trinity93 AT gmail DOT com                   |
// +---------------------------------------------------------------------------+
// |                                                                           |
// | This program is licensed under the terms of the GNU General Public License|
// | as published by the Free Software Foundation; either version 2            |
// | of the License, or (at your option) any later version.                    |
// |                                                                           |
// | This program is distributed in the hope that it will be useful,           |
// | but WITHOUT ANY WARRANTY; without even the implied warranty of            |
// | MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.                      |
// | See the GNU General Public License for more details.                      |
// |                                                                           |
// | You should have received a copy of the GNU General Public License         |
// | along with this program; if not, write to the Free Software Foundation,   |
// | Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.           |
// |                                                                           |
// +---------------------------------------------------------------------------+
//


//database queries
$_SQL[] = "
CREATE TABLE {$_TABLES['hello']} (
  hello_id int(11) NOT NULL auto_increment,
  subject varchar(100) NOT NULL default '',
  creation varchar(12) NOT NULL default '',
  email_group varchar(50) NOT NULL default '',
  quantity int(11) NOT NULL default '0',
  status tinyint(1) NOT NULL default '0',
  kind varchar(16) NOT NULL default 'campaign',
  content text NOT NULL,
  digest_preview MEDIUMTEXT NULL,
  digest_editorial MEDIUMTEXT NULL,
  digest_selection MEDIUMTEXT NULL,
  PRIMARY KEY  (hello_id)
) ENGINE=MyISAM
";

$_SQL[] = "
CREATE TABLE {$_TABLES['hello_queue']} (
  id int(11) NOT NULL auto_increment,
  expediteur varchar(100) NOT NULL default '',
  destinataire varchar(100) NOT NULL default '',
  creation varchar(12) NOT NULL default '',
  hello_id int(11) NOT NULL default '0',
  subject varchar(100) NOT NULL default '',
  content blob NOT NULL,
  priority tinyint(1) default 0,
  uid mediumint(8) NOT NULL default '0',
  PRIMARY KEY  (id)
) ENGINE=MyISAM
";

$_SQL[] = "
CREATE TABLE {$_TABLES['hello_stats']} (
  stat_id int(11) NOT NULL auto_increment,
  hello_id int(11) NOT NULL default '0',
  uid mediumint(8) NOT NULL default '0',
  sent tinyint(1) NOT NULL default '0',
  opened tinyint(1) NOT NULL default '0',
  unsubscribed tinyint(1) NOT NULL default '0',
  PRIMARY KEY  (stat_id),
  UNIQUE KEY hello_uid (hello_id, uid)
) ENGINE=MyISAM
";

$_SQL[] = "
CREATE TABLE {$_TABLES['hello_urls_clicked']} (
  click_id int(11) NOT NULL auto_increment,
  hello_id int(11) NOT NULL default '0',
  uid mediumint(8) NOT NULL default '0',
  url varchar(255) NOT NULL default '',
  click_time datetime NOT NULL,
  PRIMARY KEY  (click_id),
  KEY hello_id (hello_id),
  KEY uid (uid)
) ENGINE=MyISAM
";


$_SQL[] = "
CREATE TABLE {$_TABLES['hello_links']} (
  link_id int(11) NOT NULL auto_increment,
  token char(32) NOT NULL,
  hello_id int(11) NOT NULL default '0',
  uid mediumint(8) NOT NULL default '0',
  url text NOT NULL,
  created datetime NOT NULL,
  PRIMARY KEY (link_id),
  UNIQUE KEY token (token),
  KEY hello_id (hello_id),
  KEY uid (uid)
) ENGINE=MyISAM
";

$_SQL[] = "
CREATE TABLE {$_TABLES['hello_subscriptions']} (
  uid mediumint(8) NOT NULL,
  scope varchar(16) NOT NULL default 'campaign',
  subscribed tinyint(1) NOT NULL default '1',
  updated_at datetime NOT NULL,
  PRIMARY KEY (uid, scope),
  KEY scope_state (scope, subscribed)
) ENGINE=MyISAM
";

$_SQL[] = "
CREATE TABLE {$_TABLES['hello_subscription_events']} (
  event_id int(11) NOT NULL auto_increment,
  uid mediumint(8) NOT NULL default '0',
  scope varchar(16) NOT NULL default 'campaign',
  action varchar(16) NOT NULL default '',
  source varchar(32) NOT NULL default '',
  hello_id int(11) NOT NULL default '0',
  details varchar(255) NOT NULL default '',
  created_at datetime NOT NULL,
  PRIMARY KEY (event_id),
  KEY uid_created (uid, created_at),
  KEY scope_action (scope, action),
  KEY hello_id (hello_id)
) ENGINE=MyISAM
";

$_SQL[] = "CREATE TABLE IF NOT EXISTS {$_TABLES['hello_delivery']} (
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

$_SQL[] = "CREATE TABLE IF NOT EXISTS {$_TABLES['hello_retry']} (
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

?>