<?php
// Minimal Geeklog bootstrap for testing the shared digest presentation helpers.
$root = sys_get_temp_dir() . '/hello-digest-' . bin2hex(random_bytes(8));
mkdir($root . '/plugins', 0700, true);
symlink(dirname(__DIR__), $root . '/plugins/hello');
$_CONF = array('path' => $root . '/', 'language' => 'english', 'site_admin_url' => 'https://example.org/admin');
$_TABLES = array();
$_DB_table_prefix = 'test_';
$_HE_CONF = array('max_email' => 1);
// Read-only database doubles: any campaign/queue/statistics mutation fails the test.
function DB_query($sql)
{
    if (is_array($sql)) {
        $sql = $sql['mysql'];
    }
    if (strpos($sql, 'SELECT h.creation FROM') === 0 || strpos($sql, 'SELECT h.hello_id FROM') === 0) {
        $GLOBALS['digest_history_sql'] = $sql;
        return (object) array('rows' => $GLOBALS['digest_history_rows'], 'index' => 0);
    }
    if (strpos($sql, 'REPLACE INTO test_vars') === 0 && !empty($GLOBALS['allow_digest_write'])) {
        $GLOBALS['digest_writes'][] = $sql;
        return true;
    }
    if (!empty($GLOBALS['queue_test'])) {
        if (strpos($sql, 'SHOW COLUMNS') === 0) {
            return (object) array('rows' => strpos($sql, 'digest_') !== false ? array(array('Field'=>'digest_editorial')) : array(), 'index' => 0);
        }
        if (strpos($sql, 'INSERT INTO test_hello') === 0) {
            $GLOBALS['queue_sql'][] = $sql;
            return true;
        }
    }
    if (stripos(trim($sql), 'SELECT ') !== 0) {
        throw new RuntimeException('Preview attempted a database write: ' . $sql);
    }
    if (strpos($sql, 'FROM preview_users') !== false) {
        if (!empty($GLOBALS['queue_test']) && strpos($sql, 'LIMIT 20') === false && strpos($sql, 'WHERE uid =') === false) {
            throw new RuntimeException('Unbounded digest recipient query.');
        }
        $rows = array(array('uuid' => 2, 'username' => 'Admin', 'fullname' => 'Admin', 'email' => 'admin@example.org', 'etids' => ''));
    } elseif (strpos($sql, 'FROM preview_topics') !== false) {
        $rows = array(array('tid' => 'news'));
    } elseif (strpos($sql, 'FROM preview_stories') !== false) {
        $rows = strpos($sql, 'AND 1=0') !== false ? array() : array(array(
            'sid' => 'one', 'uid' => 2, 'day' => '2026-12-01 12:00:00', 'title' => 'Preview title',
            'introtext' => '<p>Preview excerpt</p><img src="/images/test.jpg">',
            'bodytext' => '', 'postmode' => 'html',
        ));
    } else {
        throw new RuntimeException('Unexpected query: ' . $sql);
    }
    return (object) array('rows' => $rows, 'index' => 0);
}
function plugin_getiteminfo_videos($id, $what, $uid = 0, $options = array())
{
    return array();
}
function PLG_getItemInfo($plugin, $id, $what, $uid = 0, $options = array())
{
    if ($plugin !== 'videos' || $id === '*') {
        throw new RuntimeException('Selected video must not query a collection.');
    }
    $GLOBALS['video_lookup_uid'] = $uid;
    return $GLOBALS['video_lookup_record'];
}
function DB_numRows($result) { return count($result->rows); }
function DB_fetchArray($result) { return $result->rows[$result->index++]; }
function DB_getItem($table, $column, $where) {
    if (!empty($GLOBALS['queue_test']) && $table === 'test_hello_queue') { return 0; }
    if (strpos($where, 'hello_digest_done') !== false) { return $GLOBALS['digest_recorded']; }
    throw new RuntimeException('Unexpected history variable: ' . $where);
}
function DB_escapeString($value) { return addslashes($value); }
function COM_getPermSQL($where, $uid, $access = 2, $alias = '') { return ''; }

try {
    require dirname(__DIR__) . '/functions.inc';
    $_TABLES['vars'] = 'test_vars';
    $GLOBALS['digest_recorded'] = '';
    $GLOBALS['digest_history_rows'] = array(array('creation' => '202609171420'));
    $history = HELLO_getLastCompletedDigest();
    if ($history !== array('date' => '2026-09-17 14:20:00', 'exact' => false)
        || strpos($GLOBALS['digest_history_sql'], 'Résumé quotidien') === false
        || strpos($GLOBALS['digest_history_sql'], 'NOT EXISTS') === false) {
        throw new RuntimeException('Historical digest lookup failed.');
    }
    $GLOBALS['digest_history_rows'] = array();
    if (HELLO_getLastCompletedDigest()['date'] !== '') {
        throw new RuntimeException('Missing digest history must not invent a sent date.');
    }
    $GLOBALS['digest_recorded'] = '2026-12-01 10:20:30';
    if (HELLO_getLastCompletedDigest() !== array('date' => '2026-12-01 10:20:30', 'exact' => true)) {
        throw new RuntimeException('Confirmed completion not returned.');
    }
    if (abs(strtotime(HELLO_getDigestBoundary()) - strtotime('-7 days')) > 2) {
        throw new RuntimeException('Default range must be independent of history.');
    }
    $GLOBALS['allow_digest_write'] = true;
    $GLOBALS['digest_writes'] = array();
    HELLO_recordCompletedDigest(691);
    if (count($GLOBALS['digest_writes']) !== 0) {
        throw new RuntimeException('Unfinished campaign advanced delivery history.');
    }
    $GLOBALS['digest_history_rows'] = array(array('hello_id' => 691));
    HELLO_recordCompletedDigest(691);
    if (count($GLOBALS['digest_writes']) !== 3
        || strpos($GLOBALS['digest_writes'][0], 'hello_digest_done') === false
        || strpos($GLOBALS['digest_history_sql'], 'st.sent = 1') === false) {
        throw new RuntimeException('Completed digest was not recorded.');
    }
    $GLOBALS['allow_digest_write'] = false;
    $_PLUGINS = array('videos');
    $GLOBALS['video_lookup_record'] = array('id' => 'abcdefghijk', 'title' => 'Selected video',
        'url' => 'https://example.org/videos/watch.php?v=abcdefghijk', 'date-modified' => '2026-12-02 09:00:00',
        'subtype' => 'video', 'image' => 'https://example.org/video.jpg', 'excerpt' => 'Description');
    $video = HELLO_getSelectedVideoDigestItem('abcdefghijk', '2026-12-01 00:00:00', 42);
    if ($video === null || $video['excerpt'] !== 'Description' || $GLOBALS['video_lookup_uid'] !== 42) {
        throw new RuntimeException('Selected video lookup failed.');
    }
    $GLOBALS['video_lookup_record'] = array();
    if (HELLO_getSelectedVideoDigestItem('abcdefghijk', '2026-12-01 00:00:00', 42) !== null) {
        throw new RuntimeException('Unavailable video was included.');
    }
    $_PLUGINS = array();
    $sample = '<html><body><a href="https://example.org/hello/unsubscribe.php?token=secret">Unsubscribe</a>'
        . '<img src="https://example.org/hello/track.php?h=1&amp;u=2" width="1" />'
        . '<img src="https://example.org/photo.jpg"><a href="https://example.org/article">Read</a></body></html>';
    $safe = HELLO_safeDigestPreview($sample);
    if (strpos($safe, 'secret') !== false || strpos($safe, 'track.php') !== false
        || strpos($safe, 'href=') !== false || strpos($safe, 'photo.jpg') === false
        || strpos($safe, 'Read') === false) {
        throw new RuntimeException('Digest snapshot must remove active links and tracking.');
    }
    if (strpos(HELLO_renderDigestPreview($safe), 'sandbox="allow-same-origin"') === false) {
        throw new RuntimeException('Digest snapshot must use the isolated preview renderer.');
    }
    $markdown = HELLO_digestPlainExcerpt('La taille : **framboisiers non remontants**, [guide](https://example.org) et **framboisiers remontants**.', 'documents');
    if ($markdown !== 'La taille : framboisiers non remontants, guide et framboisiers remontants.') {
        throw new RuntimeException('Markdown excerpt not cleaned: ' . $markdown);
    }
    $bbcode = HELLO_digestPlainExcerpt('Texte.[p][/p][p]Parmi les nouveautés :[/p][list][*][b]Media Gallery[/b] modernisée.[*][b]Le forum[/b] amélioré.[/list]', 'forum');
    if (strpos($bbcode, '[') !== false || strpos($bbcode, 'Media Gallery') === false || substr_count($bbcode, '•') !== 2) {
        throw new RuntimeException('Forum excerpt not cleaned: ' . $bbcode);
    }
    if (HELLO_limitDigestExcerpt(str_repeat('é', 451)) !== str_repeat('é', 447) . '...') {
        throw new RuntimeException('UTF-8 excerpt truncation failed.');
    }
    $items = array(
        array('source' => 'forum', 'id' => '1'),
        array('source' => 'maps', 'id' => '2'),
        array('source' => 'forum', 'id' => '3'),
        array('source' => 'mediagallery', 'subtype' => 'album', 'id' => '4'),
        array('source' => 'mediagallery', 'subtype' => 'media', 'id' => '5'),
    );
    $groups = HELLO_groupDigestItems($items);
    if (array_keys($groups) !== array('forum', 'maps', 'mediagallery:album', 'mediagallery:media')
        || array_column($groups['forum']['items'], 'id') !== array('1', '3')
        || $groups['maps']['label'] !== 'Maps'
        || HELLO_groupDigestItems(array()) !== array()) {
        throw new RuntimeException('Unexpected digest section grouping.');
    }
    require dirname(__DIR__) . '/language/french_france_utf-8.php';
    $groups = HELLO_groupDigestItems($items);
    if ($groups['maps']['label'] !== 'Cartes'
        || $groups['mediagallery:media']['label'] !== 'MediaGallery — Média'
        || HELLO_digestSourceLabel('stories') !== 'Articles') {
        throw new RuntimeException('Unexpected French digest labels.');
    }
    $heading = HELLO_digestEmailSectionHeading('<Forum>');
    if (strpos($heading, '<h2 ') !== 0 || strpos($heading, '&lt;Forum&gt;</h2>') === false) {
        throw new RuntimeException('Invalid email section heading.');
    }
    $_CONF = array_merge($_CONF, array(
        'site_name' => 'Preview site', 'site_url' => 'https://example.org',
        'site_mail' => 'admin@example.org', 'noreply_mail' => 'noreply@example.org',
        'date' => '%Y-%m-%d', 'shortdate' => '%Y-%m-%d',
        'contributedbyline' => 0, 'emailstorieslength' => 1,
    ));
    $_TABLES = array_merge($_TABLES, array(
        'users' => 'preview_users', 'stories' => 'preview_stories',
        'topics' => 'preview_topics', 'topic_assignments' => 'preview_topic_assignments',
    ));
    $_USER = array('uid' => 2);
    $_PLUGINS = array();
    $LANG08 = array(30 => 'Digest');
    $options = array(
        'since' => '2026-12-01 00:00:00', 'subject' => 'Preview subject',
        'intro' => 'Preview introduction', 'sources' => array('stories'),
        'selected_items' => array('stories:one'),
    );
    $_TABLES['userprefs'] = 'preview_userprefs';
    $GLOBALS['queue_test'] = true;
    $GLOBALS['queue_sql'] = array();
    $result = HELLO_emailUserTopics(false, false, $options);
    if ($result !== $LANG_HELLO01['digest_preparing'] || count($GLOBALS['queue_sql']) !== 1
        || strpos($GLOBALS['queue_sql'][0], "'digest', 2,") === false) {
        throw new RuntimeException('Digest approval must create only a blocked preparation job.');
    }
    $progress = HELLO_emailUserTopics(false, false, $options, false,
        array('id' => 42, 'cursor' => 0, 'creation' => '202612030900'));
    if ($progress !== array('cursor' => 2, 'done' => true)
        || count($GLOBALS['queue_sql']) !== 2
        || strpos($GLOBALS['queue_sql'][1], 'INSERT INTO test_hello_queue') !== 0) {
        throw new RuntimeException('Digest preparation must build a bounded recipient batch.');
    }
    $_HE_CONF['suspended_domains'] = 'example.org';
    $before = count($GLOBALS['queue_sql']);
    $progress = HELLO_emailUserTopics(false, false, $options, false,
        array('id' => 42, 'cursor' => 0, 'creation' => '202612030900'));
    if ($progress !== array('cursor' => 2, 'done' => true) || count($GLOBALS['queue_sql']) !== $before) {
        throw new RuntimeException('Suspended digest recipient must advance cursor without queuing.');
    }
    $_HE_CONF['suspended_domains'] = '';
    $excluded = $options + array('domain_mode'=>'exclude','domain_list'=>'example.org');
    $progress = HELLO_emailUserTopics(false, false, $excluded, false,
        array('id' => 42, 'cursor' => 0, 'creation' => '202612030900'));
    if ($progress !== array('cursor' => 2, 'done' => true) || count($GLOBALS['queue_sql']) !== $before) {
        throw new RuntimeException('Excluded digest recipient must advance cursor without queuing.');
    }
    $GLOBALS['queue_test'] = false;
    if (HELLO_digestTopicReason(array('news'), HELLO_digestStoryTopics(2,'other',true)) !== 'eligible'
        || HELLO_digestTopicReason(array('news'), HELLO_digestStoryTopics(2,'other',false)) !== 'topic_preference'
        || HELLO_digestTopicReason(array('news'), HELLO_digestStoryTopics(2,'-',true)) !== 'topics_optout'
        || HELLO_digestTopicReason(array('private'), HELLO_digestStoryTopics(2,'',true)) !== 'topic_permission') {
        throw new RuntimeException('Editorial mode must respect explicit opt-outs and ACLs.');
    }
    $card = HELLO_digestPromotionCard('one','Approved <title>');
    if (!HELLO_digestArchiveHasPromotion($card,'one') || !HELLO_digestArchiveHasArticle($card,'one')
        || strpos($card,'Approved &lt;title&gt;')===false || strpos($card,'<img')!==false) {
        throw new RuntimeException('Promotion must contain only approved, escaped information.');
    }
    $preview = HELLO_emailUserTopics(true, false, $options, true);
    foreach (array('Preview site', 'Preview introduction', 'Articles</h2>', 'Preview title',
        'Preview excerpt', 'https://example.org/images/test.jpg', 'article.php?story=one') as $expected) {
        if (strpos($preview, $expected) === false) {
            throw new RuntimeException('Missing preview content: ' . $expected);
        }
    }
    foreach (array('/hello/track.php', '/hello/click.php', '/hello/unsubscribe.php') as $blocked) {
        if (strpos($preview, $blocked) !== false) {
            throw new RuntimeException('Preview contains a live tracking or unsubscribe endpoint.');
        }
    }
    // Mixed selections must retain native articles alongside provider items.
    $_PLUGINS = array('videos');
    $GLOBALS['video_lookup_record'] = array('id' => 'abcdefghijk', 'title' => 'Selected video',
        'url' => 'https://example.org/videos/watch.php?v=abcdefghijk',
        'date-modified' => '2026-12-02 09:00:00', 'subtype' => 'video', 'excerpt' => 'Video excerpt');
    $options['sources'] = array('stories', 'videos');
    $options['selected_items'] = array('stories:one', 'videos:abcdefghijk');
    $mixed = HELLO_emailUserTopics(true, false, $options, true);
    if (strpos($mixed, 'Preview title') === false || strpos($mixed, 'Selected video') === false) {
        throw new RuntimeException('Mixed digest preview lost native articles or provider items.');
    }
    $_PLUGINS = array();
    $options['sources'] = array('stories');
    // The form preview must use the same request ordering as the test send.
    $form = file_get_contents(dirname(__DIR__) . '/admin/digest.php');
    $render = strpos($form, 'HELLO_emailUserTopics(true, false, $options, true)');
    $refresh = strpos($form, 'HELLO_getDigestCandidates($sources, $since');
    if ($render === false || $refresh === false || $render >= $refresh) {
        throw new RuntimeException('Digest preview must render before collection refresh.');
    }
    $options['selected_items'] = array('forum:one');
    if (HELLO_emailUserTopics(true, false, $options, true) !== '') {
        throw new RuntimeException('Plugin-only selection unexpectedly includes articles.');
    }
    $gallery = HELLO_digestGalleryGrid(array(
        array('id' => '123456', 'title' => '123456', 'subtype' => 'media', 'image' => 'https://example.org/thumb.jpg',
            'preview_image' => 'https://example.org/display.jpg', 'url' => 'https://example.org/photo', 'excerpt' => ''),
        array('id' => '2', 'title' => 'Film', 'subtype' => 'media', 'mime_type' => 'video/mp4',
            'image' => 'https://example.org/film.jpg', 'url' => 'https://example.org/video', 'excerpt' => ''),
    ));
    if (strpos($gallery, '123456') !== false || strpos($gallery, 'display.jpg') === false
        || strpos($gallery, 'thumb.jpg') !== false || strpos($gallery, 'Voir la vidéo') === false
        || substr_count($gallery, '<a href=') !== 2) {
        throw new RuntimeException('Unexpected MediaGallery digest rendering.');
    }
    foreach (array('550 spam detected' => 'spam', '550 5.1.1 User unknown' => 'invalid',
        '550 5.7.1 Message refused' => 'policy', '421 try again later' => 'temporary',
        '550 unspecified' => 'unknown') as $diagnostic => $expected) {
        if (HELLO_classifyDelivery($diagnostic) !== $expected) {
            throw new RuntimeException('Incorrect delivery classification: ' . $diagnostic);
        }
    }
    $policy = array('limit' => 60, 'threshold' => 3, 'pause' => 3600);
    if (!HELLO_domainBlocked(array('attempts' => 60, 'until' => 0), $policy, 100)
        || !HELLO_domainBlocked(array('attempts' => 1, 'until' => 101), $policy, 100)
        || HELLO_domainBlocked(array('attempts' => 1, 'until' => 100), $policy, 100)
        || HELLO_deliveryDomain('Name@FREE.FR') !== 'free.fr') {
        throw new RuntimeException('Incorrect delivery domain guardrail.');
    }
    $headers = HELLO_testUnsubscribeHeaders(2, 'admin@example.org', 'digest');
    if (strpos($headers['List-Unsubscribe'], '&test=1') === false
        || HELLO_unsubscribeHash('admin@example.org', true) === HELLO_unsubscribeHash('admin@example.org', false)
        || $headers['List-Unsubscribe-Post'] !== 'List-Unsubscribe=One-Click') {
        throw new RuntimeException('Test unsubscribe headers must remain isolated.');
    }
    $reports = HELLO_retryParse("person@example.org | 550 spam detected\n<other@free.fr>: host mx said: 550 5.7.1 refused\ninvalid@example.org | 550 5.1.1 user unknown\nperson@example.org | 550 spam detected\nheader@example.org");
    if (count($reports) !== 3 || $reports['person@example.org'] !== 'spam'
        || $reports['other@free.fr'] !== 'policy' || $reports['invalid@example.org'] !== 'invalid') {
        throw new RuntimeException('Incorrect batch rejection parsing');
    }
    $_CONF['site_url'] = 'https://example.org';
    $body = '<a href="https://example.org/hello/unsubscribe.php?h=' . HELLO_unsubscribeHash('admin@example.org',false)
        . '&amp;u=2&amp;hid=42&amp;scope=digest">Unsubscribe</a>'
        . '<img src="https://example.org/hello/track.php?h=42&amp;u=2" />'
        . '<a href="https://example.org/article.php?h=42">Article</a>';
    $rebound = HELLO_retryRebind($body,42,99,2,'admin@example.org','digest');
    if (strpos($rebound,'hid=99')===false || strpos($rebound,'track.php?h=99')===false
        || strpos($rebound,'article.php?h=42')===false || HELLO_retryScope('retry_digest') !== 'digest') {
        throw new RuntimeException('Retry tracking isolation failed');
    }
    $rows = array(array('uid'=>2,'address_hash'=>'a','state'=>'eligible'),array('uid'=>3,'address_hash'=>'b','state'=>'duplicate'));
    if (HELLO_retrySignature($rows) !== HELLO_retrySignature(array($rows[0]))
        || HELLO_retrySignature($rows) === HELLO_retrySignature(array())) {
        throw new RuntimeException('Retry approval signature failed');
    }
    echo "Digest section, delivery policy and read-only preview tests passed.\n";
} finally {
    unlink($root . '/plugins/hello');
    rmdir($root . '/plugins');
    rmdir($root);
}
