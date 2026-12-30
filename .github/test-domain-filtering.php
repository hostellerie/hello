<?php
require dirname(__DIR__) . '/delivery.inc';
function check($condition, $message) {
    if (!$condition) { throw new RuntimeException($message); }
}
$_HE_CONF = array('suspended_domains' => ' FREE.FR; orange.fr, free.fr ');
check(HELLO_suspendedDomains() === array('free.fr','orange.fr'), 'Normalization');
check(HELLO_domainSuspended('a@FREE.FR'), 'Case insensitive');
check(!HELLO_domainSuspended('a@notfree.fr'), 'Exact matching');
check(!HELLO_domainSuspended('a@sub.free.fr'), 'No implicit subdomain matching');
check(HELLO_parseDomains('free.fr, @example.org') === false, 'Invalid token');
check(HELLO_parseDomains('*.free.fr') === false, 'No wildcard');
check(HELLO_parseDomains(array()) === false, 'Invalid type');
check(!HELLO_domainAllowed('a@free.fr','include',array('free.fr')), 'Global wins');
check(HELLO_domainAllowed('a@notfree.fr','exclude',array('free.fr')), 'Exact exclusion');
check(!HELLO_domainAllowed('a@example.org','include',array('free.fr')), 'Include only');
check(HELLO_domainSelection(array('domain_mode'=>'include')) === false, 'Empty inclusion');
check(HELLO_domainSelection(array('domain_mode'=>'exclude')) === false, 'Empty exclusion');
$selection = HELLO_domainSelection(array('domain_mode'=>'exclude','domain_list'=>'example.org'));
check(HELLO_domainCounts(array('a@FREE.FR','b@orange.fr','c@example.org','d@notfree.fr'),$selection)
    === array('total'=>4,'global'=>2,'local'=>1,'final'=>1), 'Counts');
check(HELLO_domainCounts(array('a@free.fr','b@example.org'),$selection)['final'] === 0, 'All excluded');
$vars = array('subject'=>'Hello','domain_mode'=>'all');
$signature = HELLO_domainConfirmation($vars,array('2:a@example.org','3:b@example.org'));
check($signature === HELLO_domainConfirmation($vars + array('domain_confirm'=>$signature),array('3:b@example.org','2:a@example.org')), 'Confirmation stable');
check($signature !== HELLO_domainConfirmation($vars,array('2:a@example.org')), 'Audience change');
$_HE_CONF['suspended_domains'] = '';
check(!HELLO_domainSuspended('a@free.fr'), 'Reactivation');
check($signature !== HELLO_domainConfirmation($vars,array('2:a@example.org','3:b@example.org')), 'Configuration change invalidates confirmation');
$_HE_CONF['suspended_domains'] = '@free.fr';
check(HELLO_domainSuspended('a@example.org'), 'Fail closed');
echo "Domain filtering regression tests passed.\n";

function SEC_inGroup($name) { return $name === 'Root' && !empty($GLOBALS['test_root']); }
$_CONF = array('site_admin_url'=>'https://example.org/custom-admin');
$GLOBALS['test_root'] = true;
$form = HELLO_configurationForm('hello', 'Configuration');
check(strpos($form, 'method="post"') !== false, 'Configuration uses POST');
check(strpos($form, 'action="https://example.org/custom-admin/configuration.php"') !== false, 'Custom admin path');
check(strpos($form, 'name="conf_group" value="hello"') !== false, 'Hello configuration group');
check(strpos($form, 'href=') === false, 'No GET configuration link');
$GLOBALS['test_root'] = false;
check(HELLO_configurationForm('hello', 'Configuration') === '', 'Configuration navigation restricted to Root');
echo "Configuration navigation tests passed.\n";
