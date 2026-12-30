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

if (!SEC_hasRights('user.mail')) {
    COM_output(COM_createHTMLDocument(COM_showMessageText($MESSAGE[36], $MESSAGE[30])));
    exit;
}

/** Link to a provider's public item without changing the digest selection. */
function HELLO_digestContentLink($item)
{
    $title = htmlspecialchars((string) $item['title'], ENT_QUOTES, 'UTF-8');

    $url = isset($item['url']) ? trim(html_entity_decode((string) $item['url'], ENT_QUOTES, 'UTF-8')) : '';
    $parts = parse_url($url);
    if (!is_array($parts) || empty($parts['host']) || empty($parts['scheme'])
        || !in_array(strtolower($parts['scheme']), array('http', 'https'), true)
        || preg_match('/[\x00-\x20\x7f]/', $url)) {
        return $title;
    }

    return '<a class="hello-content-link" href="' . htmlspecialchars($url, ENT_QUOTES, 'UTF-8')
        . '" target="_blank" rel="noopener noreferrer">' . $title . '</a>';
}

function HELLO_send_digest()
{
    global $_CONF, $_TABLES, $LANG_HELLO01, $PHP_SELF, $_USER;

    $digest_item_limit = HELLO_getDigestItemLimit();

    $display = HELLO_domainWarning();
    $confirmation = '';

    if ($_CONF['emailstories'] != 1) {
        $display .= '<p>' . $LANG_HELLO01['not_enabled1'] . '</p>' . LB;
        $display .= '<blockquote><code>$_CONF[\'emailstories\'] = 1;</code></blockquote>' . LB;
        $display .= '<p>' . $LANG_HELLO01['not_enabled2'] . '</p>' . LB;
        return $display;
    }


    $last_digest = HELLO_getLastCompletedDigest();
    $last_sent = $last_digest['date'];
    $default_since = HELLO_getDigestBoundary();

    $since = isset($_POST['digest_since']) ? trim($_POST['digest_since']) : $default_since;
    $subject = isset($_POST['digest_subject'])
        ? trim($_POST['digest_subject'])
        : '[' . $_CONF['site_name'] . '] ' . $LANG_HELLO01['digest_default_subject'];
    $intro = isset($_POST['digest_intro_text']) ? trim($_POST['digest_intro_text']) : '';

    $available_sources = HELLO_getAvailableDigestSources();
    $sources = array('stories');
    if (isset($_POST['digest_source']) && is_array($_POST['digest_source'])) {
        $sources = array();
        foreach ($_POST['digest_source'] as $source_id) {
            $source_id = strtolower(trim((string) $source_id));
            if (isset($available_sources[$source_id])) {
                $sources[] = $source_id;
            }
        }
        $sources = array_values(array_unique($sources));
    }

    $selected = array();
    if (isset($_POST['digest_item']) && is_array($_POST['digest_item'])) {
        foreach ($_POST['digest_item'] as $item_key) {
            $item_key = trim((string) $item_key);
            if (strpos($item_key, ':') !== false) {
                $selected[] = $item_key;
            }
        }
        $selected = array_values(array_unique($selected));
    }

    if (isset($_POST['digest_story']) && is_array($_POST['digest_story'])) {
        foreach ($_POST['digest_story'] as $sid) {
            $sid = trim((string) $sid);
            if ($sid !== '') {
                $selected[] = $sid;
            }
        }
        foreach (array_values(array_unique($selected)) as $legacy_sid) {
            if (strpos($legacy_sid, ':') === false) {
                $selected[] = 'stories:' . $legacy_sid;
            }
        }
        $selected = array_values(array_unique($selected));
    }

    $dt = DateTime::createFromFormat('Y-m-d H:i:s', $since);
    if (!$dt || $dt->format('Y-m-d H:i:s') !== $since) {
        $display .= COM_showMessageText($LANG_HELLO01['digest_invalid_since'], 'error');
        $since = $default_since;
    }

    $test_address = isset($_POST['test_address']) && is_string($_POST['test_address']) ? trim($_POST['test_address']) : '';
    if ($test_address === '') { $test_address = $_USER['email']; }
    $options = array(
        'since' => $since,
        'subject' => $subject,
        'intro' => $intro,
        'sources' => $sources,
        'selected_items' => $selected,
        'editorial' => true,
        'promote_private' => isset($_POST['promote_private']),
    );

    $selection = HELLO_domainSelection($_POST);
    if ($selection !== false) {
        $options = array_merge($options, $selection);
    }
    $is_action = isset($_POST['sendit']) || isset($_POST['testit']) || isset($_POST['previewit']);
    $valid_action = $is_action && SEC_checkToken();
    if ((isset($_POST['sendit']) || isset($_POST['testit'])) && $valid_action) {
        if ($selection === false) {
            $display .= COM_showMessageText($LANG_HELLO01['domain_invalid'], 'warning');
        } elseif (empty($selected)) {
            $display .= COM_showMessageText($LANG_HELLO01['digest_select_one'], 'warning');
        } elseif (count($selected) > $digest_item_limit) {
            $display .= COM_showMessageText(
                sprintf($LANG_HELLO01['digest_limit_exceeded'], $digest_item_limit),
                'warning'
            );
        } elseif (isset($_POST['testit'])) {
            if (!COM_isEmail($test_address)) {
                $display .= COM_showMessageText($LANG_HELLO01['delivery_invalid_address'], 'warning');
            } elseif (HELLO_domainSuspended($test_address)) {
                $display .= HELLO_domainWarning();
            } else {
                $options['test_address'] = $test_address;
                $display .= HELLO_emailUserTopics(true, true, $options);
            }
        } else {
            $prefs = isset($_TABLES['user_attributes']) ? $_TABLES['user_attributes'] : $_TABLES['userprefs'];
            $res = DB_query("SELECT DISTINCT u.uid,u.email FROM {$_TABLES['users']} u INNER JOIN $prefs p ON p.uid=u.uid"
                . " WHERE u.uid > 1 AND u.status=3 AND u.email<>'' AND p.emailfromadmin=1"
                . " AND NOT EXISTS (SELECT 1 FROM {$_TABLES['hello_subscriptions']} hs WHERE hs.uid=u.uid AND hs.scope='digest' AND hs.subscribed=0)", 1);
            if (!$res) {
                return $display . COM_showMessageText($LANG_HELLO01['digest_prepare_error'], 'error');
            }
            $emails = array();
            $recipients = array();
            while ($row = DB_fetchArray($res)) {
                $emails[] = $row['email'];
                $recipients[] = $row['uid'] . ':' . $row['email'];
            }
            $counts = HELLO_domainCounts($emails, $selection);
            $confirmation = HELLO_domainConfirmation($options, $recipients);
            $display .= HELLO_domainCountsHtml($counts);
            if ($counts['final'] === 0) {
                $display .= COM_showMessageText($LANG_HELLO01['domain_empty'], 'warning');
                $confirmation = '';
            } elseif (isset($_POST['domain_confirm']) && is_string($_POST['domain_confirm'])
                && hash_equals($confirmation, $_POST['domain_confirm'])) {
                $display .= HELLO_emailUserTopics(true, false, $options);
                return $display;
            }
        }
    }

    // Render the approved selection before refreshing discovery, just like
    // the test send above. Collection providers can change request globals
    // or permission caches; their refresh must not affect this preview.
    $show_preview = isset($_POST['previewit']) && $valid_action && !empty($selected)
        && count($selected) <= $digest_item_limit;
    $preview = $show_preview ? HELLO_emailUserTopics(true, false, $options, true) : '';

    $failed_sources = array();
    $stories = HELLO_getDigestCandidates($sources, $since, (int) $_USER['uid'], $failed_sources);
    foreach ($failed_sources as $failed_source) {
        $display .= COM_showMessageText(sprintf($LANG_HELLO01['digest_source_failed'], htmlspecialchars($failed_source, ENT_QUOTES, 'UTF-8')), 'warning');
    }

    $display .= '<p>' . $LANG_HELLO01['digest_intro'] . '</p>';
    $display .= '<p><strong>' . $LANG_HELLO01[$last_sent !== '' && !$last_digest['exact'] ? 'digest_last_historical' : 'digest_last_sent'] . '</strong> '
        . ($last_sent !== '' ? htmlspecialchars($last_sent, ENT_QUOTES, 'UTF-8') : $LANG_HELLO01['never'])
        . '</p>';

    $digest_action = $_CONF['site_admin_url'] . '/plugins/hello/digest.php';
    $display .= '<form action="' . htmlspecialchars($digest_action, ENT_QUOTES, 'UTF-8') . '" method="post">';
    $display .= '<h3>1. ' . $LANG_HELLO01['digest_sources_label'] . '</h3><div class="hello-fields">';

    $display .= '<label for="digest_since"><strong>' . $LANG_HELLO01['digest_since_label'] . '</strong></label>';
    $display .= '<input id="digest_since" type="text" name="digest_since" value="'
        . htmlspecialchars($since, ENT_QUOTES, 'UTF-8') . '" placeholder="YYYY-MM-DD HH:MM:SS" />';

    $display .= '</div>';

    $available_sources = HELLO_getAvailableDigestSources();
    $display .= '<div class="hello-sources">';
    foreach ($available_sources as $source_id => $source_label) {
        $label = HELLO_digestSourceLabel($source_id);
        $display .= '<label><input type="checkbox" name="digest_source[]" value="'
            . htmlspecialchars($source_id, ENT_QUOTES, 'UTF-8') . '"'
            . (in_array($source_id, $sources, true) ? ' checked' : '') . ' /> '
            . htmlspecialchars($label, ENT_QUOTES, 'UTF-8') . '</label>';
    }

    $display .= '</div><p>';
    $display .= '<input type="submit" name="refreshdigest" value="'
        . $LANG_HELLO01['digest_refresh_button'] . '" />';
    $display .= '</p>';

    $display .= '<h3>2. ' . $LANG_HELLO01['digest_articles_label'] . '</h3>';
    $display .= '<p style="margin:0 0 6px 0; color:#666;">' . $LANG_HELLO01['digest_candidate_filter'] . '</p>';
    $display .= '<p style="margin:0 0 10px 0; color:#666;">'
        . sprintf($LANG_HELLO01['digest_limit_hint'], $digest_item_limit)
        . ' <strong><span id="digest-selected-count">0</span> / '
        . (int) $digest_item_limit . '</strong></p>';
    if (empty($stories)) {
        $display .= '<p>' . $LANG_HELLO01['no_stories'] . '</p>';
        $display .= '<p style="color:#666;">' . $LANG_HELLO01['digest_refresh_hint'] . '</p>';
    } else {
        $display .= '<div class="hello-candidates">';
        $auto_selected = 0;
        foreach (HELLO_groupDigestItems($stories) as $group) {
            $display .= '<div class="hello-digest-section"><h4 class="hello-digest-heading">'
                . htmlspecialchars($group['label'], ENT_QUOTES, 'UTF-8') . '</h4>';
            foreach ($group['items'] as $story) {
                $item_key = (string) $story['source'] . ':' . (string) $story['id'];
                $checked = '';
                if (empty($_POST)) {
                    if ($auto_selected < $digest_item_limit) {
                        $checked = ' checked';
                        $auto_selected++;
                    }
                } elseif (in_array($item_key, $selected, true)) {
                    $checked = ' checked';
                }
                $display .= '<div class="hello-candidate">';
                $display .= '<input class="hello-digest-item" type="checkbox" name="digest_item[]" value="'
                    . htmlspecialchars($item_key, ENT_QUOTES, 'UTF-8') . '" aria-label="'
                    . htmlspecialchars($story['title'], ENT_QUOTES, 'UTF-8') . '"' . $checked . ' /> ';
                $display .= '<strong>' . HELLO_digestContentLink($story) . '</strong>';
                if ($story['date'] !== '') {
                    $display .= ' <small>(' . htmlspecialchars($story['date'], ENT_QUOTES, 'UTF-8') . ')</small>';
                }
                $display .= '</div>';
            }
            $display .= '</div>';
        }
        $display .= '</div>';

    }

    $display .= '<h3>3. ' . $LANG_HELLO01['digest_message_step'] . '</h3><div class="hello-fields">';
    $display .= '<label for="digest_subject"><strong>' . $LANG_HELLO01['digest_subject_label'] . '</strong></label>';
    $display .= '<input id="digest_subject" type="text" name="digest_subject" value="'
        . htmlspecialchars($subject, ENT_QUOTES, 'UTF-8') . '" maxlength="100" />';

    $display .= '<label for="digest_intro_text"><strong>' . $LANG_HELLO01['digest_intro_label'] . '</strong></label>';
    $display .= '<textarea id="digest_intro_text" name="digest_intro_text" rows="5">'
        . htmlspecialchars($intro, ENT_QUOTES, 'UTF-8') . '</textarea>';

    $display .= '</div>';
    $display .= '<p>' . $LANG_HELLO01['digest_editorial_mode_note'] . '</p>';
    $display .= '<p><label><input type="checkbox" name="promote_private" value="1"'
        . ($options['promote_private'] ? ' checked="checked"' : '') . ' /> <strong>'
        . $LANG_HELLO01['digest_promote_private'] . '</strong></label><br />'
        . $LANG_HELLO01['digest_promote_private_help'] . '</p>';
    $display .= '<h3>4. ' . $LANG_HELLO01['digest_send_step'] . '</h3>';
    $display .= HELLO_domainFields($_POST);
    $display .= '<input type="hidden" name="domain_confirm" value="' . htmlspecialchars($confirmation, ENT_QUOTES, 'UTF-8') . '" />';
    if (!empty($stories)) {
        $display .= '<p><label for="test_address">' . $LANG_HELLO01['delivery_test_address'] . '</label> '
            . '<input type="text" id="test_address" name="test_address" value="' . htmlspecialchars($test_address, ENT_QUOTES, 'UTF-8') . '" /></p>';
        $display .= '<div class="hello-actions">';
        $display .= '<input type="submit" name="previewit" value="' . $LANG_HELLO01['digest_preview_button'] . '" /> ';
        $display .= '<input type="submit" name="testit" value="' . $LANG_HELLO01['btn_test'] . '" /> ';
        $display .= '<input type="submit" name="sendit" value="' . ($confirmation !== '' ? $LANG_HELLO01['domain_confirm'] : $LANG_HELLO01['digest_queue_button']) . '" />';
        $display .= '</div>';
    }

    if (isset($_USER['uid']) && (int) $_USER['uid'] > 1) {
        $display .= '<details class="hello-details"><summary>' . $LANG_HELLO01['tracking_test_title'] . '</summary>'
            . HELLO_testTrackingStatusHtml((int) $_USER['uid'], 'digest') . '</details>';
    }

    $display .= '<input type="hidden" name="' . CSRF_TOKEN . '" value="' . SEC_createToken() . '" />';
    $display .= '</form>';

    $display .= '<script>(function(){'
        . 'var limit=' . (int) $digest_item_limit . ';'
        . 'var boxes=document.querySelectorAll(".hello-digest-item");'
        . 'var counter=document.getElementById("digest-selected-count");'
        . 'function update(){'
        . 'var count=0; for(var i=0;i<boxes.length;i++){if(boxes[i].checked){count++;}}'
        . 'if(counter){counter.textContent=count;}'
        . 'for(var j=0;j<boxes.length;j++){boxes[j].disabled=!boxes[j].checked&&count>=limit;}'
        . '}'
        . 'for(var k=0;k<boxes.length;k++){boxes[k].addEventListener("change",update);}'
        . 'update();'
        . '})();</script>';

    if ($show_preview) {
        $display .= '<div class="hello-digest-preview">';
        $display .= '<h4>' . $LANG_HELLO01['digest_preview_title'] . '</h4>';
        $display .= '<p><strong>' . htmlspecialchars($subject, ENT_QUOTES, 'UTF-8') . '</strong></p>';
        if ($preview === '') {
            $display .= '<p>' . $LANG_HELLO01['no_stories'] . '</p>';
        } else {
            $display .= HELLO_renderDigestPreview($preview);
        }
        $display .= '</div>';
    }

    return $display;
}

$display .= hello_admin_menu($LANG_HELLO01['digest_page_title'], '');
$display .= '<div class="hello-workspace">' . HELLO_send_digest() . '</div>';
$display .= COM_endBlock(COM_getBlockTemplate('_admin_block', 'footer'));
COM_output(HELLO_adminDocument($display));
?>
