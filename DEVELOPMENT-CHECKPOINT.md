# Hello 2.3.1 — Domain filtering checkpoint

Status: IN PROGRESS — not ready for production. No merge or release authorized.

Base: hello-2.3.0. Branch: develop/domain-filtering.

Completed (not yet tested): strict exact-domain parser and selection helpers, global queue SQL exclusion before LIMIT, transport guard returning null for suspension, migration and default config, initial validation and bilingual UI strings/helpers.

Next: wire campaign and digest forms, counts and explicit confirmation; preserve selection in async digest options; reject invalid filters; distinguish suspended test sends; audit retry and manual pages; verify config validation against Geeklog; add automated tests, lint, version metadata, documentation and distribution workflow; verify ZIP and SHA-256; record status in hostellerie/todo.

Important: existing queued suspended recipients must remain pending, without attempts or telemetry errors; excluded new recipients must not enter the queue; global suspension wins. Preserve tracking, unsubscribe, digest cursor and existing retry safeguards. Update this checkpoint at each coherent development milestone with actual tests, remaining issues and next action.

## Checkpoint 2026-12-30 — d45cba5

Campaign and digest controls, audience counts, explicit confirmation fingerprints, test-address suspension checks, and asynchronous digest filtering committed. The digest options already persist via JSON; filtered rows advance the existing UID cursor. Campaign filters are applied before queue insertion. No PHP lint or integration tests have been executed yet.

Next action: audit confirmation round trips (campaign POST changes and editor normalization), digest eligibility counts versus actual generated content and changing audience, and existing queue preservation. Verify configuration validation and direct-send call sites, retry behavior and manual admin warning. Add unit tests and CI, update version metadata and docs, build and verify ZIP/SHA-256. Do not deploy until these checks pass. No merge or release.

## Checkpoint — retry and manual queue

Existing queued suspended messages remain pending; new campaigns/digests exclude suspended recipients before insertion. New targeted retries classify suspended addresses separately and do not queue them; existing retries remain protected by the queue guard. Manual queue ready count excludes suspended domains and shows a warning. FR/EN retry status added. No tests run yet. Next: add automated tests, audit config validation and campaign confirmation, version metadata, CI restricted to develop/domain-filtering (never push to hello-2.3.0), archive verification, docs and Todo. Current code through 8867e07.

## Checkpoint — regression suite and 2.3.1 metadata

Added .github/test-domain-filtering.php and digest cursor regression cases. Updated autoinstall.php, plugin.json, README.md and ROADMAP.md to 2.3.1. Tests are committed but not yet executed. Next: verify Geeklog configuration validation API and campaign confirmation normalization; add queue mock regression; configure build workflow for this branch only, run CI, inspect results, verify committed archive and SHA, log Todo. Do not merge or deploy. Source through 85654f8.

## Checkpoint — native configuration navigation correction

Initial build run 52733558837 succeeded, including PHP lint and regression tests; archive SHA-256 f783e796efef403e9de435932c072c482773b66fc530d3005b3ea31b228e6a6a. User reported incorrect configuration link in real testing. Following hostellerie/memorandum docs/ux/plugin-admin-navigation.md, replace GET configuration links with native POST forms submitting conf_group, using site_admin_url and Root access checks. Updated domain warning, menu configuration action and Core encoding warning; added regression checks. Source through 4acacfc5. Rebuild triggered by this checkpoint commit. Verify new CI results and checksum before installing corrected archive. Remaining: real Geeklog validation, queue tests, Todo update; no merge or official release.

## Checkpoint — PHP 8.1 CLI bootstrap

Production administrator confirmed PHP 8.1.34 CLI, corrected lib-custom.php, then reproduced missing HTTP_USER_AGENT and REQUEST_URI in Geeklog 2.2.2. Supplying seven HTTP environment defaults allowed Hello cron to finish with exit status 0; actual delivery counts not yet verified. Commit d0e81b4 initializes these defaults before lib-common.php without overriding existing values. This checkpoint triggers rebuild. Verify CI, archive and checksum, then test both sites with original cron commands. No merge or release.

## Production validation — 2026-12-30

Administrator confirms corrected Hello 2.3.1 archive installed and emails are being sent successfully by cron. Build 52745421151 succeeded; archive SHA-256 7295ad9bc41a1b49b4302c832085c872e54ba217c00454b996c8127865647237. PHP 8.1 CLI bootstrap fix validated in production. Detailed domain suspension and reactivation tests not separately confirmed. Geeklog 2.2.3 Beta 2 source still accesses HTTP_USER_AGENT without guard; REQUEST_URI is guarded. Memorandum updated in fc08d4f. No merge or official release. [skip ci]

Upstream tracking: [Geeklog issue #1352](https://github.com/Geeklog-Core/geeklog/issues/1352) opened on 2026-12-30 for missing HTTP_USER_AGENT during CLI bootstrap. Retain the Hello compatibility workaround pending a verified upstream fix.
