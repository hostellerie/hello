# Hello for Geeklog — Roadmap 2.3.0

## Status

**Planning branch:** `hello-2.3.0`

Hello 2.3.0 should prepare the plugin for the broader Geeklog interoperability architecture while preserving its current role: communication with registered Geeklog users through newsletters, digests and email campaigns.

The goal is not to turn Hello into Hub, Marketing, Analytics or an AI plugin.

Hello should become a clean **communication service** that can consume structured Geeklog content and expose safe campaign operations to trusted internal or external consumers.

---

## 1. Current role to preserve

Hello already provides:

- HTML email campaigns to Geeklog user groups;
- story digest generation and preview;
- legacy scheduled digest code that must be changed in 2.3.0 so live digest delivery is never automatic by default;
- personalized messages;
- queued bulk delivery;
- configurable messages per execution;
- strict hourly send limit;
- pause/resume/stop controls;
- administrator test messages;
- click tracking;
- open tracking;
- campaign statistics;
- subscriber statistics;
- browser-confirmed unsubscribe;
- RFC 8058 one-click unsubscribe;
- multisite-aware CLI cron usage;
- Geeklog mail integration.

These capabilities remain the operational foundation of 2.3.0.

---

## 2. Architectural position

Hello should be treated as the **registered-user communication layer** in the Geeklog ecosystem.

```text
Content plugins / Core
        |
        | shared content contract
        v
      Hub
 context / relationships
        |
        v
      Hello
 campaign / digest / queue / delivery
        |
        v
 registered Geeklog users
```

Hello may also be called directly by trusted services:

```text
Connector
   ↓
Hello public service surface
   ↓
campaign draft / test / status / queue action
```

Hello must not require ChatGPT, Hub or a future Marketing plugin in order to function.

---

## 3. Main 2.3.0 objective

Move from a **Stories-specific digest implementation** toward a **generic structured-content digest capability** without breaking current story digests.

Today, the inherited digest logic directly queries Geeklog Stories and can be invoked by Geeklog's scheduled-task path. This inherited automatic-send behavior is **not** the target behavior for 2.3.0.

The target direction is:

```text
Stories
Documents
Maps
Videos
Forum
Store (future public-product provider)
Static Pages
other compatible content plugins
        |
        | plugin_getiteminfo_* collection contract
        v
      Hello
        |
 digest builder
```

The existing Stories path should remain available as a compatibility fallback until the generic path is proven.

---

## 3A. Digest delivery and editorial approval policy

Hello 2.3.0 must treat **digest preparation** and **digest delivery** as separate operations.

The default behavior must be:

```text
new content detected
        ↓
digest candidates prepared
        ↓
administrator reviews / edits
        ↓
administrator explicitly queues or sends
        ↓
delivery
```

A scheduled task may detect new content, refresh candidate lists or prepare a draft, but it must **not queue or send a live digest automatically by default**.

### Required default

```text
Automatic live digest sending = disabled
```

If a future automatic-send option is implemented, it must:

- be an explicit Hello configuration option;
- default to disabled on fresh installations and upgrades;
- clearly state that enabling it can send email without administrator review;
- never be inferred merely from Geeklog's global `emailstories` setting;
- use the same recipient, unsubscribe, rendering, throttling and statistics paths as a manually approved digest;
- provide a visible last-run / next-eligible-run status;
- remain independently disableable without disabling queue processing.

### Digest editorial workflow

The administrator should be able to prepare a digest as a small newsletter with:

- configurable subject;
- editable introduction message;
- candidate content collected since a selected date;
- default start date based on the last **approved/sent digest**, not merely the last scheduled-task execution;
- source selection;
- individual item selection/deselection;
- preview;
- administrator test send;
- explicit final queue/send action.

Suggested workflow:

```text
Last approved digest: 2026-09-17 08:30

Collect content since:
[2026-09-17 08:30]

Subject:
[LE CORDISTE] Les dernières publications

Introduction:
[editable message]

Sources:
[x] Stories
[x] Static Pages
[x] Documents
[x] Maps
[ ] Forum
[ ] Store
[ ] Tickets

Items:
[x] Article A
[x] Article B
[ ] Article C
[x] Document D

[Preview] [Send test] [Queue digest]
```

The existing `lastemailedstories` value may be used as a migration/fallback input, but 2.3.0 should model the digest boundary as operational state owned by Hello rather than as a hidden side effect of a scheduled send.

---

## 4. Shared Geeklog content contract

Hello should consume the common conventions documented in the Memorandum rather than read another plugin's database tables.

Preferred content source interface:

```php
plugin_getiteminfo_PLUGIN('*', $what, $uid, $options)
```

Expected fields where available:

```text
id
type
subtype
title
url
description / excerpt
date-created
date-modified
author
image
category / topic
```

Recommended collection options:

```text
since
limit
order
```

These collection options are advisory optimizations, not mandatory compatibility requirements. Providers may ignore one or all of them. Hello must enforce the requested date boundary, final ordering and result limit after normalization.

Hello should not require every plugin to expose identical optional fields.

---

## 5. 2.3.0 Phase A — Interoperability audit

Before changing digest behavior:

- inventory current Story-specific SQL in Hello;
- identify all places where Story fields are assumed;
- identify current topic-preference dependencies;
- document current digest rendering inputs;
- identify which logic can become generic;
- identify which logic must remain Story-specific;
- test `PLG_getItemInfo()` behavior on Geeklog 2.2.2 and 2.2.3;
- test compatible content plugins as they become available;
- define fallbacks where collection APIs are missing.

Deliverable:

- documented source adapter boundary;
- no functional regression to current story digests.

---

## 6. Phase B — Generic content-source adapters

Introduce an internal source abstraction that normalizes content before rendering.

Conceptual normalized item:

```php
array(
    'type' => 'documents',
    'id' => '123',
    'title' => 'Example',
    'url' => 'https://example.org/...',
    'excerpt' => '...',
    'image' => '',
    'date' => '...',
    'source_label' => 'Documents'
);
```

Possible internal adapters:

```text
HELLO_getStoryItems()
HELLO_getPluginItems($plugin, $options)
HELLO_normalizeDigestItem()
```

Names are illustrative, not frozen APIs.

Requirements:

- no direct SQL into other plugins;
- current Stories support preserved;
- missing optional fields handled safely;
- permission-aware collection where supported;
- stable canonical URLs supplied by owning plugin;
- duplicate items avoided.

---

## 7. Phase C — Multi-source digest configuration

Allow administrators to choose which compatible content sources may contribute to a digest.

Possible configuration:

```text
Stories        enabled
Documents      enabled
Maps           disabled
Videos         enabled
Forum          disabled
Store          disabled
Tickets        disabled
Static Pages   enabled
```

Do not assume every content plugin belongs in every newsletter.

Possible per-source options later:

```text
maximum items
created vs modified
category/topic filter
include image
source heading
```

The first 2.3.0 editorial controls should remain simple and useful:

- subject;
- introduction;
- content-since date;
- enabled sources;
- individual candidate selection;
- preview;
- test;
- explicit queue/send.

Start simple before introducing complex rules.

---

## 8. Phase D — Hub-assisted digests

If Hub is installed, Hello may optionally consume Hub-provided context.

Potential uses:

- get items related to a pillar;
- get recently changed items connected to a topic;
- retrieve an editorially approved related-content set;
- create a thematic digest candidate list.

Preferred model:

```text
Hub determines relevance/relationships
        ↓
Hello receives normalized candidate items
        ↓
Hello builds campaign/digest
```

Hello must not:

- maintain its own Hub relationship graph;
- query Hub tables directly;
- duplicate orphan or dependency logic;
- require Hub for normal campaigns.

---

## 9. Phase E — Public Hello service surface

Prepare a narrow public service API usable by other trusted Geeklog components and future external adapters.

Possible read operations:

```text
hello.list_campaigns
hello.get_campaign
hello.get_campaign_stats
hello.get_queue_status
hello.get_subscriber_summary
```

Possible controlled actions:

```text
hello.create_campaign_draft
hello.update_campaign_draft
hello.send_test
hello.queue_campaign
hello.pause_campaign
hello.resume_campaign
hello.stop_campaign
```

Live sending must remain separate from draft creation or update.

Possible high-risk action:

```text
hello.send_campaign
```

The exact service names and implementation mechanism should be aligned with Geeklog's shared service/resource architecture, preferably using `PLG_invokeService()` or the future common Data/API layer where appropriate.

---

## 9A. Transactional message queue for trusted plugins

**Status: approved roadmap addition for 2.3.0 (24 December 2026); implementation and qualification pending.** Extend the existing Hello queue rather than introducing another mail delivery engine. A plugin may request delivery of a specific message without creating a newsletter campaign or depending on Hello for its normal individual CMS mail operations.

Typical use cases include large batches of explicitly authorized account invitations, account lifecycle notifications and private service notifications. The originating plugin owns the business action, recipient eligibility, content, purpose and any activation links. Hello owns queueing, throttling, transport, retry policy and delivery diagnostics.

### Public service contract (proposed)

Use the existing trusted Geeklog service boundary, preferably `PLG_invokeService()` where supported. Illustrative operations (names are not frozen):

- `hello.enqueue_transactional` — submit an individual message or bounded batch, accepting an authenticated source identity, recipient, rendered subject/body, priority, expiry time and a caller-provided idempotency key.
- `hello.get_transactional_status` — return authorized, source-scoped status for an opaque queue reference or batch, without disclosing unrelated recipients or message bodies.
- `hello.cancel_transactional` — cancel pending work belonging to the authorized source; cancellation cannot retract a message already submitted to the transport.

Reject unauthorized callers, invalid recipients, expired requests and unsafe headers. No anonymous endpoint or general-purpose relay. Separate high-risk send permission from read-only status; enforce site and source isolation, including for batch requests. A repeated or concurrent request with the same source/site/idempotency key must not create another queued message; do not claim exactly-once inbox delivery when a transport outcome is uncertain.

### Delivery and quotas

- Reuse the authoritative queue processor, per-execution limit, hourly cap, per-recipient-domain guardrails, cooldowns and delivery diagnostics; count both campaign and transactional submissions against the same applicable budgets. No priority, manual action or retry may bypass the configured safety limits.
- Allow explicit priorities for time-sensitive transactional work while preserving fair progress for ordinary campaigns. Bound batch size, use lock-safe processing, prevent overlapping workers from overshooting limits, and expire stale messages before submission.
- Distinguish queued, submitted/accepted by transport, deferred, failed, expired, cancelled and unknown outcomes. Retries must be bounded and safe; do not retry expired activation messages, or automatically resend on uncertain transport acceptance. Transport acceptance is not proof of final delivery.
- Evaluate an optional, explicitly configured shared sending budget across sites sharing a mail-provider quota. Default to existing site isolation; coordinate only quota counters/locks within the configured scope, never recipient data or campaign content across sites. Document deployment constraints and fail safely when a shared limit cannot be enforced.

### Consent, privacy and independence

- Distinguish genuine transactional/service mail from editorial or promotional communication. A source must not relabel a marketing campaign as transactional to evade subscription preferences; an invitation with promotional content must use the applicable campaign eligibility and unsubscribe path.
- Do not apply newsletter unsubscribe links, open pixels or click rewriting to genuine transactional messages by default. Marketing consent and membership are independent. Do not expose activation/recovery secrets in status, diagnostic or administrative logs; minimize and expire stored recipient data and sensitive message bodies, and respect deletion requests and retention settings.
- Callers remain independent: use native mail for individual essential operations when Hello is absent; bulk operations requiring a controlled queue must be deferred or explicitly disabled rather than silently falling back to an unthrottled mail loop. Never silently duplicate a submission through fallback after an ambiguous result.
- Preserve existing campaign/digest workflows, explicit editorial approval and existing schema upgrades. No direct SQL into another plugin and no forced dependency on a specific caller.

### Qualification

Add tests for authorized and rejected service calls, repeated/concurrent submissions, bulk queueing, expiry, priorities, aggregate and per-domain quota compliance across campaign and transactional jobs, retry/cancellation, absent Hello, privacy, source/site isolation, optional shared-quota coordination and existing campaign/digest regressions. Report actual supported environments; test with a local mail capture service before any live mailing.

---

## 10. Connector readiness

Hello 2.3.0 should prepare safe capabilities for the future Geeklog Connector without adding ChatGPT-specific code.

Potential capability groups:

```text
hello.campaigns.read
hello.stats.read
hello.queue.read
hello.subscribers.summary
hello.campaigns.draft
hello.campaigns.test
hello.campaigns.queue
hello.campaigns.control
hello.campaigns.send
```

Personally identifiable subscriber data must be a separate capability.

For example:

```text
hello.stats.read
```

must not imply:

```text
hello.personal_data.read
```

Default external access should favor aggregated data.

---

## 11. Subscriber privacy and consent boundaries

Hello currently relies heavily on Geeklog's registered-user email preference (`emailfromadmin`) for subscription state.

That is too broad for the 2.3.0 digest model. A user who chooses **unsubscribe from digest** must not thereby opt out of unrelated Hello/admin mailing-list messages.

2.3.0 must therefore define separate consent/subscription boundaries for at least:

```text
Hello/admin mailing eligibility
Digest subscription
```

The existing `emailfromadmin` preference may still participate in eligibility for administrative mail, but the digest unsubscribe action must be scoped to the digest.

2.3.0 should provide an administrator-facing **subscription event manager** showing who changed state, when, for which scope and through which mechanism.

Minimum event fields:

```text
user / uid
scope: campaign | digest
action: subscribe | unsubscribe
source: email_link | one_click | admin | profile | bounce
campaign/digest id when applicable
date/time
context/details
```

The current subscription state and the append-only event history must be stored separately. A new event must be appended rather than overwriting historical evidence.

2.3.0 should document clearly:

- where each subscription preference is stored;
- which unsubscribe scope applies to campaigns versus digests;
- which actions can change it;
- which service methods may expose it;
- which data is personally identifiable;
- retention behavior for tracking data;
- whether statistics are aggregate or user-level.

Any future Connector integration must not expose subscriber email addresses merely to obtain campaign performance statistics.

Possible separation:

```text
campaign summary
    sent / opened / clicked / unsubscribed

subscriber summary
    counts and rates

subscriber personal detail
    separately privileged
```

---

## 11A. Community-oriented communication management

**Direction agreed on 24 December 2026; incremental roadmap item, not a new standalone community-management product or a release blocker.**

Hello should progressively evolve its existing Subscribers administration toward a **Community** view: a communication-oriented overview of the site's native members, their mailing eligibility and their engagement. This is an extension of existing subscriber management, not a second account directory, identity manager, CRM or general-purpose community platform.

### Ownership boundaries

- Geeklog Core owns accounts, authentication, profiles, permissions, account creation, recovery and deletion. Hello reads native account information through supported APIs and preserves the existing ownership and authorization boundaries.
- Hello owns mailing eligibility and subscription preferences within its scopes, communication history, consent-aware recipient selection, delivery diagnostics and communication campaigns.
- Gift remains responsible for gift campaigns and their acquisition/activation measurements. Optional integrations use documented public services only; neither plugin depends on the other or duplicates the other's measurements.
- External or historical mailing lists remain distinct from native membership records. Use existing CMS import or migration tools for occasional account migrations, with appropriate authorization, deduplication and consent checks; do not create accounts silently or infer mailing consent from membership.

### Incremental scope

Start with the current subscriber manager and existing recorded data. Add only indicators and recipient filters that support a concrete communication action:

- native member count, eligible newsletter/digest subscribers and subscription breakdown;
- recent registrations and, if reliable native activity evidence exists, recent active/inactive members using clearly documented time windows and definitions;
- communication history, delivery failures and relevant opt-outs;
- segments for new members, existing eligible subscribers, members eligible for reactivation and other explicitly justified communication needs;
- authorized, previewable recipient selection for Hello campaigns; retain explicit approval for editorial sends.

Do not treat an email open, a missing statistic or a recent account as proof of membership activity or identity. Use unknown/not available when the underlying CMS or plugin cannot supply trustworthy evidence. Do not enable tracking merely to populate the view; prefer existing aggregate information, minimize personal data and preserve retention and access controls. Show counts and eligibility separately; recheck current eligibility at sending time. Respect separate scopes for transactional and editorial messages (§9A and §11).

### Validation and limits

Audit the existing subscriber manager and native user APIs first; identify gaps from actual communication workflows. Deliver small improvements within Hello only when they demonstrably help those workflows. Test accuracy, permissions, opt-outs, account deletion, site isolation and no regression in existing subscriber administration or mail delivery. Defer advanced lifecycle management, generalized scoring/tagging, detailed CRM features and standalone community-management functionality unless a recurring unmet need justifies them.

The same product boundary can guide a future native implementation for WordPress; do not assume identical CMS account or activity APIs.

---

## 11B. Independent communication preferences and new Gift notifications

**Direction approved on 24 December 2026 — future scope, no release assignment or implementation yet.** Manage the following four communication categories through a consistent, site-local member preference interface, shared in purpose with a future Hello for WordPress:

| Category | Eligibility and behavior |
|---|---|
| Gift announcements | Default member recipient segment (`Gift Subscribers` in Geeklog), distinct Gift eligibility and scoped unsubscribe; explicit opt-in where required, no presumed permission to send. |
| Newsletter | Maintain its own subscription and unsubscribe preference (preserve the existing campaign/admin mailing scope and its history). |
| Digest | Maintain its own subscription and unsubscribe preference, independently from newsletter and Gift. |
| Transactional messages | Classify and manage separately under §9A. Necessary account/security/service messages are not newsletter subscriptions; permit preferences for optional service notifications where appropriate, without suppressing necessary messages or using the category for promotional mail. |

Membership and all newsletter/digest/Gift subscription states remain independent. Never automatically enroll a member because they register, recover a gift or subscribe to another category. A new gift announcement is promotional/editorial, not transactional. Apply the appropriate subscription eligibility at queueing and again before delivery, scoped unsubscribe, applicable global suppressions and the shared queue limits. Preserve previous opt-outs; migrations must not infer a new Gift opt-in from a newsletter or digest subscription. Record changes in the existing append-only subscription event model, including origin and date; offer a clear view of current individual preferences. Keep optional tracking disabled where not appropriate.

### Static Core/Hello audit — 24 December 2026

Reviewed Geeklog v2.2.2 and v2.2.3-b2 source and Hello `hello-2.3.0` (static inspection, not runtime qualification):

- Core administrative group mail normally filters `user_attributes.emailfromadmin = 1`; the `overstyr` override bypasses that filter. Profile-to-user mail also applies sender-specific email preferences. Never use an override for Gift, digest or newsletter delivery simply to bypass a refusal.
- Core `USER_createAndSendPassword()` and `USER_requestPassword()` send via `COM_mail()` without testing `emailfromadmin`. Preserve this independence for necessary transactional account/service messages; continue enforcing account status, destination validity, applicable delivery safeguards and source-specific authorization. Audit other transactional call sites and test opted-out accounts before broad conclusions.
- Core's native daily digest uses `emailstories`, the initial default `emailstoriesperdefault`, and topic subscriptions stored in `user_attributes.etids` (empty string = all allowed topics; `-` = no topics; otherwise selected topic IDs). `COM_emailUserTopics()` does not filter `emailfromadmin`.
- Hello 2.3.0 currently filters `emailfromadmin=1` for digest selection as well as its own explicit digest opt-out; Story selection also consumes `etids`, while generic editorial sources are intentionally not blocked by the Story-topic opt-out. Audit and reconcile these overlapping controls before changing eligibility. A previously refused message must not silently become eligible. Clarify native Story-topic selection versus explicit overall Hello digest consent, avoid duplicate native/Hello digest deliveries, and test combinations at preparation and dispatch. Existing helper fallback of unknown subscription scope to `campaign`, and missing rows defaulting to subscribed, must not be reused for new Gift opt-ins.
- **Revised decision, 24 December 2026:** use a dedicated native `Gift Subscribers` group as the default recipient segment for existing and future active members, except members with a recorded Gift refusal; keep it free of administrative or other permission grants. Default segment membership is not proof of consent or permission to send. Hello owns the authoritative Gift communication preference and lawful delivery eligibility, including existing refusals, scoped opt-out history and global suppressions. A Gift unsubscribe must stop delivery immediately and remove the recipient from the group via a supported Gift service (or reconcile safely when the provider is unavailable); group rebuilds, upgrades and new logins must never restore a withdrawn subscription. Rejoining the group after an opt-out requires a new explicit choice. Where prior specific consent is required, obtain it before sending; a member without evidence of eligible communication remains a candidate, not a subscribed recipient. If another lawful opt-out regime applies, verify and document it and prior notice/opposition rights before enabling default delivery. WordPress may implement equivalent recipient selection using native members and a scoped preference, without changing their roles. This revises the prior optional-group proposal, not the separation of consent from membership.

References: [Core admin mail](https://github.com/Geeklog-Core/geeklog/blob/v2.2.2/public_html/admin/mail.php#L216-L225), [account mail](https://github.com/Geeklog-Core/geeklog/blob/v2.2.2/system/lib-user.php#L138-L179), [password recovery](https://github.com/Geeklog-Core/geeklog/blob/v2.2.2/public_html/users.php#L104-L157), [native digest](https://github.com/Geeklog-Core/geeklog/blob/v2.2.2/public_html/lib-common.php#L5142-L5160), [Hello implementation](https://github.com/hostellerie/hello/blob/hello-2.3.0/functions.inc). No code or production settings changed.

### Optional Gift integration

Gift may offer a clear, unchecked “Notify me by email when a new gift is available” choice on the authenticated member gift page, without conditioning access or recovery on this choice. Hello owns the preference, its history and delivery. Expose narrowly authorized, site- and member-scoped public operations for reading/updating the Gift preference and, when explicitly configured/approved, requesting a new-gift announcement using a stable campaign/event reference. Names and implementation are to be designed; no direct cross-plugin table access. The recipient set and unsubscribe link must target the Gift scope, not the broader newsletter. Deduplicate repeated publication events and keep announcements distinct from transactional service email. Default to explicit approval and no automatic live send unless an administrator has explicitly opted into a dedicated, reviewed mode. Gift works normally without Hello or a compatible communication service; hide the optional subscription action when no provider is available.

Qualification: independent unsubscribe/resubscribe, no implicit opt-in, existing consent migration, multiple gifts/sources, repeated events, missing provider, permission/CSRF checks, cancellations and queue limits, transactional-vs-editorial eligibility, native member identity and account deletion. This is incremental work, not a reason to block current release candidates.

---

## 12. Campaign statistics API

Create normalized internal/public statistics helpers instead of requiring consumers to read Hello tables.

Possible campaign summary:

```php
array(
    'campaign_id' => 12,
    'sent' => 780,
    'opened' => 220,
    'unique_clickers' => 18,
    'unsubscribed' => 4,
    'open_rate' => 28.2,
    'click_rate' => 2.3,
    'unsubscribe_rate' => 0.5
);
```

Rates should be calculated by Hello, which remains authoritative for its tracking semantics.

Consumers such as Hub, Connector or future Marketing should not reconstruct Hello metrics from database tables.

---

## 13. Queue service cleanup

Formalize queue operations behind internal functions/services so the admin UI, cron and future Connector do not implement separate mutation logic.

Target operations:

```text
get queue status
process queue
pause campaign
resume campaign
stop campaign
```

Requirements:

- one authoritative implementation path;
- ACL checks at service boundary;
- CSRF for browser-admin actions;
- Connector/service authentication handled separately from browser CSRF;
- audit/logging of state changes;
- no GET-based destructive action in future refactoring;
- safe behavior under repeated calls.

---

## 14. Campaign lifecycle model

Clarify campaign states.

Possible conceptual states:

```text
draft
queued
sending
paused
completed
stopped
failed
```

Current database state should be reviewed before changing schema.

Do not introduce a migration merely for naming consistency unless it provides clear operational value.

The service API should return a normalized state even if legacy persisted values remain simpler internally.

---

## 15. Draft versus send safety

Key 2.3.0 rules:

> **Creating or updating a campaign must never implicitly send it.**

> **Preparing, refreshing or scheduling a digest must never implicitly send a live digest unless the administrator has explicitly enabled a dedicated automatic-send option.**

The automatic-send option, if implemented, must be disabled by default.

Separate actions:

```text
create draft
update draft
send test
queue/send live campaign
```

This separation is required for safe future Connector/agent use.

---

## 16. Administrator test workflow

Preserve and improve the existing test system.

Requirements:

- test goes to currently logged-in administrator;
- `[TEST]` subject remains obvious;
- test open/click tracking remains isolated from live statistics;
- simulated unsubscribe/resubscribe must not change real preferences;
- multi-source digests must use the same rendering path as live digest as far as practical;
- service API may expose a `send_test` operation only to authorized administrators.

---

## 17. Digest rendering

Refactor digest rendering so it consumes normalized items rather than Story database rows.

Rendering must be usable by preview, administrator test and live delivery so that approval is performed against substantially the same content that will be queued.

A generic item renderer should support graceful degradation:

```text
Title       required
URL         required
Excerpt     optional
Image       optional
Source      optional
Date        optional
```

The renderer should preserve current email-safe behavior:

- responsive images;
- plain-text alternative;
- SMTP-safe HTML line handling;
- direct canonical URL before optional tracking rewrite.

---

## 18. Topic and interest model

Current Story digests can use Geeklog topic interests.

Do not force the same topic model onto every plugin.

2.3.0 should distinguish:

```text
Story user-topic preferences
        vs
Generic plugin content selection
```

Possible future options:

- plugin-provided topic/category metadata;
- Hub pillar/topic context;
- administrator-selected digest source filters;
- future Marketing segments.

Do not build a new universal interest-profile database in Hello.

---

## 19. Future Marketing relationship

Hello should not become the future Marketing plugin.

Future separation:

```text
Marketing
  profiles / consent projections / tags / segments / scoring
        ↓
Hello
  campaign / queue / delivery / unsubscribe / tracking
```

Possible future Marketing-to-Hello actions:

```text
send campaign to authorized segment
trigger lifecycle email
provide recipient set reference
```

The exact contract is outside 2.3.0 unless needed to avoid a blocking design choice.

---

## 20. Common Events readiness

Hello should be prepared to consume or emit future common Geeklog events without becoming the universal event bus.

Possible future events emitted by Hello:

```text
hello.campaign.created
hello.campaign.queued
hello.campaign.sent
hello.campaign.paused
hello.campaign.completed
hello.email.opened
hello.link.clicked
hello.user.unsubscribed
```

Names are conceptual until a shared event specification exists.

Tracking events involving user identity must respect privacy and consent rules defined by the wider architecture.

---

## 21. Multisite

Hello 2.3.0 must preserve site isolation.

Requirements:

- use active `$_CONF` and `$_TABLES` context;
- no shared campaign state across sites unless explicitly designed;
- cron remains site-selectable;
- external service calls resolve the active site explicitly;
- no credential or queue leakage across sites;
- shared plugin files must remain safe during staggered site upgrades.

Follow the Memorandum multisite and shared-files upgrade rules.

---

## 22. Security review priorities

Before exposing any new public service:

- review every state-changing action;
- move destructive browser operations toward POST where not already done;
- enforce `hello.edit` and any finer future permissions at the service layer;
- validate campaign IDs and user IDs;
- escape all SQL values appropriately;
- escape HTML output by context;
- preserve safe tracking-token behavior;
- preserve same-site / stored-destination validation for legacy redirects;
- keep cron CLI-only;
- ensure service errors do not leak sensitive data;
- protect subscriber PII;
- add audit logs for external/service-triggered actions.

---

## 23. Potential permission split

Current `hello.edit` may be sufficient for the existing UI, but future service/Connector usage may justify finer permissions.

Potential future features:

```text
hello.view
hello.edit
hello.send_test
hello.send
hello.stats
hello.subscribers
```

Do not add permissions mechanically. Add them only where a real privilege boundary exists.

At minimum, live sending and subscriber personal-data access should be evaluated as distinct high-risk capabilities.

---

## 24. Backward compatibility

Target remains:

- Geeklog 2.2.2 minimum, with 2.2.3 as the compatibility target;
- PHP 5.6 through PHP 8.x where practical.

Requirements:

- no PHP syntax above the supported floor in shared code;
- feature detection preferred where Geeklog APIs differ;
- use the common Advanced Editor and `Geeklog\Mail` APIs available in Geeklog 2.2.2 and later; preserve raw textarea mode when the editor is disabled;
- new shared-file code must work before each site's persisted upgrade completes;
- database migrations must be non-destructive and repeatable where practical.

---

## 25. Proposed 2.3.0 implementation order

### Implemented foundation (current branch)

The current `hello-2.3.0` branch now includes:

- automatic live digest sending disabled by default;
- scoped `campaign` / `digest` subscription state;
- append-only subscription event history and administrator viewer;
- POST + CSRF for administrator subscription changes;
- structural campaign kind (`campaign` / `digest`);
- multi-source editorial digest builder with editable content-since date, subject and introduction;
- source selection and individual content-item selection;
- preview, administrator test and explicit queue actions;
- digest boundary advanced only after at least one real recipient is queued;
- generic provider images are rendered in preview/email when the provider exposes `image`.

The Story implementation is now behind a normalized item/source boundary. Hello also auto-discovers enabled plugins exposing the shared `plugin_getiteminfo_PLUGIN()` contract, so compatible providers can appear without Hello-specific SQL or release coupling.

### Provider readiness

Current state on the development branch:

| Source | Hello support | Provider collection contract |
|---|---|---|
| Stories | Ready | Native adapter |
| Static Pages | Ready | Available through Geeklog Item Info |
| Documents | Ready when plugin branch is installed | Verified collection contract with permissions, `since`, `limit`, `order` |
| Maps | Ready when plugin branch is installed | Verified collection contract with permissions, `since`, `limit`, `order` |
| Videos | Ready when plugin branch is installed | Verified persistent/editorial collection with `since`, `limit`, `order` |
| Forum | Ready on updated branches | Collection contract aligned with permissions, `since`, `limit`, `order` and capabilities |
| MediaGallery | Ready with MediaGallery 2.0.0 | Permission-aware media collection with `since`, `limit`, `order`, normalized thumbnail/image |
| Store | Deferred | Public product contract is planned in Store roadmap after catalogue/publication semantics stabilize |
| Tickets | Not an editorial source | Private transactional user/admin workflow; keep outside editorial digest discovery |

Hello must not add direct SQL fallbacks for external plugins merely to make them appear as sources. The owning plugin should expose the shared collection contract first.

### Normalized provider field matrix

The currently verified providers expose the following fields relevant to Hello:

| Provider | title | url | excerpt | dates | image | type/subtype |
|---|---:|---:|---:|---:|---:|---:|
| Documents | yes | yes | yes | created + modified | yes | yes |
| Maps | yes | yes | yes | created + modified | optional/none | yes |
| Videos | yes | yes | yes | created + modified | yes | yes |
| Forum | yes | yes | yes | created + modified | optional/none | yes |
| MediaGallery 2.0.0 | yes | yes | yes | created + modified* | yes | yes |

`* MediaGallery currently maps both created and modified to its authoritative media upload timestamp until a distinct media-modified timestamp exists.

Hello must treat `excerpt`, `image`, source label and date as optional presentation fields. Only a stable ID, title and canonical/public URL are required for an item to become a digest candidate.



### P0 — Audit, consent and send safety

1. Document current campaign/digest/queue flows.
2. Remove the current implicit live digest send from the default scheduled-task behavior.
3. Make manual review/approval the default digest workflow.
4. Separate digest unsubscribe from the broader `emailfromadmin` mailing preference.
5. Add persistent scoped subscription state plus append-only subscription event history.
5. Define the operational “last approved/sent digest” state and administrator-editable content-since date.
6. Add configurable digest subject and editable introduction to the 2.3.0 design.
7. Audit configuration labels/tooltips and remove obsolete duplicate admin-menu HTML where unused.
8. Align configuration declarations with the Memorandum configuration guidance.
9. Identify Story-specific assumptions.
10. Review subscriber-data exposure and state-changing endpoints.
11. Define normalized campaign and statistics helpers.

### P1 — Internal service boundaries

12. Centralize campaign statistics.
13. Centralize queue status/control.
14. Separate draft, test and live-send operations cleanly.
15. Define normalized campaign states.

### P2 — Generic editorial digests

16. Add normalized digest-item model.
17. Keep Stories adapter.
18. Add generic `PLG_getItemInfo()` collection adapter.
19. Add administrator source selection.
20. Add individual candidate selection/deselection.
21. Add digest preview and reusable test/live rendering path.
22. Add multi-source rendering tests.
23. Validate Stories plus Static Pages and external providers (Documents, Maps, Videos, Forum and MediaGallery 2.0.0). Keep Tickets outside editorial provider discovery.

### P3 — Hub integration

24. Define optional Hub service consumption.
25. Support Hub-provided candidate/context lists without direct Hub SQL.
26. Test thematic digest workflow.

### P4 — External/resource readiness

27. Expose safe read-only Hello services.
28. Add campaign-draft service.
29. Add administrator test service.
30. Add queue-control services.
31. Add live-send service only after permissions/audit review.
31a. Implement and qualify the trusted transactional enqueue/status/cancel service defined in §9A, reusing the queue and quota controls; evaluate optional shared-budget coordination separately.
31b. Audit current subscriber administration for the communication-oriented Community view (§11A); prioritize only demonstrated gaps and do not make this exploratory extension a release blocker.

### P5 — Documentation and compatibility

32. Document API/service capabilities.
33. Document digest consent and automatic-send semantics.
34. Test Geeklog 2.2.2 and 2.2.3.
35. Test PHP 5.6 and current supported PHP 8.x target.
36. Test multisite and staggered shared-file upgrades.

---

## 26. 2.3.0 completion criteria

Hello 2.3.0 should be considered ready when:

- existing campaigns still work;
- Story digest preparation still works without automatic live sending by default;
- a live digest requires explicit administrator queue/send approval unless a dedicated automatic-send option has been explicitly enabled;
- any automatic-send option is disabled by default;
- digest unsubscribe does not disable unrelated Hello/admin mailing eligibility;
- the administrator can see and control the digest content-since boundary, subject and introduction;
- digest rendering accepts normalized content items;
- at least one compatible non-Story source can be consumed through a generic Geeklog contract;
- Hub integration is optional and does not create direct dependencies;
- campaign statistics are available through a normalized helper/service;
- queue controls use an authoritative internal implementation;
- the trusted transactional queue service is documented and qualified, with separate delivery semantics, consent boundaries, source/site isolation, idempotency, expiry and shared applicable quotas; optional cross-site quota coordination is evaluated and its supported scope documented;
- draft, test and live send are separate operations;
- personal subscriber data is not exposed by generic statistics services;
- the plugin can be safely consumed by a future provider-neutral Connector;
- multisite and compatibility tests pass.

---

## Design rule

> **Hello owns communication. It consumes shared Geeklog content and optional Hub context, then manages campaign drafting, queueing, delivery, unsubscribe handling and engagement statistics, and provides controlled transactional delivery for trusted plugins. It must not become the relationship graph, marketing profile store, external API gateway or AI layer.**

## 2.3.1 — Administrative domain filtering

- Global suspension and per-campaign/digest inclusion or exclusion; exact matching.
- Preserve existing suspended queue entries and skip new excluded recipients.
- Bilingual controls, recipient counts and confirmation; retry and manual queue integration.
- Regression checks and development archive validation required before release.
