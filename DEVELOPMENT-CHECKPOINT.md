# Hello 2.3.1 — Domain filtering checkpoint

Status: IN PROGRESS — not ready for production. No merge or release authorized.

Base: hello-2.3.0. Branch: develop/domain-filtering.

Completed (not yet tested): strict exact-domain parser and selection helpers, global queue SQL exclusion before LIMIT, transport guard returning null for suspension, migration and default config, initial validation and bilingual UI strings/helpers.

Next: wire campaign and digest forms, counts and explicit confirmation; preserve selection in async digest options; reject invalid filters; distinguish suspended test sends; audit retry and manual pages; verify config validation against Geeklog; add automated tests, lint, version metadata, documentation and distribution workflow; verify ZIP and SHA-256; record status in hostellerie/todo.

Important: existing queued suspended recipients must remain pending, without attempts or telemetry errors; excluded new recipients must not enter the queue; global suspension wins. Preserve tracking, unsubscribe, digest cursor and existing retry safeguards. Update this checkpoint at each coherent development milestone with actual tests, remaining issues and next action.
