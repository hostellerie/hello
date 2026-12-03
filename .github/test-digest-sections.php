<?php
// Minimal Geeklog bootstrap for testing the shared digest presentation helpers.
$root = sys_get_temp_dir() . '/hello-digest-' . bin2hex(random_bytes(8));
mkdir($root . '/plugins', 0700, true);
symlink(dirname(__DIR__), $root . '/plugins/hello');
$_CONF = array('path' => $root . '/', 'language' => 'english');
$_TABLES = array();
$_DB_table_prefix = 'test_';
$_HE_CONF = array('max_email' => 1);
try {
    require dirname(__DIR__) . '/functions.inc';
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
    echo "Digest section tests passed.\n";
} finally {
    unlink($root . '/plugins/hello');
    rmdir($root . '/plugins');
    rmdir($root);
}
