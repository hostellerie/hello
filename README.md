# Geeklog Hello Plugin

![Version](https://img.shields.io/badge/version-2.3.0-blue.svg)
![Geeklog](https://img.shields.io/badge/Geeklog-2.2.2%2B-green.svg)
![PHP](https://img.shields.io/badge/PHP-5.6%20to%208.x-green.svg)

**Hello 2.3.0 (development branch)** is a newsletter, digest and email campaign plugin for Geeklog CMS. It provides queued bulk delivery, article digests, subscriber management, engagement statistics, configurable throttling and standards-based unsubscribe handling.

Version 2.2.1 focuses on deliverability, safer tracking, administrator testing, queue control and security while preserving compatibility with Geeklog 2.1.1 through 2.2.2.

> **Development note for the `hello-2.3.0` branch:** the inherited automatic Story-digest scheduled task has now been neutralized. A live digest requires administrator review and an explicit queue action. Any future automatic-send mode must be a dedicated option, explicitly enabled and disabled by default.

## Key features

- Send HTML email campaigns to Geeklog user groups.
- Build digests from recently published stories.
- Keep digest tracking and deliverability simple with exactly one promotional link per article: the final read-article call-to-action. Titles are plain text and links embedded in excerpts are removed while visible content is preserved.
- Normalize digest images for email clients by removing fixed width/height values and applying responsive `max-width:100%` styling, preventing blocked remote images from reserving an oversized layout box.
- Use the canonical `article.php?story=<sid>` article URL in digest links so they work even when Geeklog URL rewriting and URL routing are disabled.
- Personalize messages with user information.
- Queue bulk email instead of sending an entire campaign in one request.
- Process queued recipients by ascending UID so low-UID administrative accounts are reached early.
- Configure the number of messages processed per execution.
- Configure a strict hourly sending limit.
- Pause, resume, stop or manually process queued campaigns.
- Track unique opens with an optional first-party 1×1 pixel.
- Track clicks with optional short first-party redirect tokens.
- Review campaign, subscriber, open and click statistics.
- Search and inspect subscribers from the Hello administration.
- Support browser-confirmed unsubscribe and resubscribe.
- Support RFC 8058 `List-Unsubscribe-Post` one-click unsubscribe.
- Send administrator test messages with a complete simulated unsubscribe/resubscribe workflow.
- English and French language files are included.

## Compatibility

Hello 2.3.0 targets:

- Geeklog 2.2.2 minimum; Geeklog 2.2.3 is the compatibility target.
- PHP 5.6 through PHP 8.x, subject to the PHP version supported by the selected Geeklog release.
- Geeklog mail backends (`mail`, `sendmail`, SMTP/SMTPS) through the Geeklog mail layer.

Hello uses `Geeklog\Mail::send()` directly for all messages, with HTML and plain-text alternatives for HTML campaigns. Geeklog 2.2.2 and later provide the required mail and Advanced Editor APIs. Older Geeklog-specific editor and mail fallbacks have been removed; existing Hello database upgrades and historical tracking links remain supported.

### Hello 2.3.0 development branch — Geeklog 2.2.3

The campaign composer uses Geeklog's common Advanced Editor API with the configured
CKEditor or TinyMCE adapter and respects both the site setting and the user's editor
preference. If an editor is disabled or unavailable, the same campaign form remains
usable as a raw HTML textarea, including its scheduling fields.

The integration script is `admin/hello-editor.js`; include it when deploying the
plugin administration files. The campaign subject and HTML body are escaped when
restoring the form after a test or validation error.

JavaScript integration checks with simulated editor adapters pass. Browser testing
on Geeklog 2.2.3, Geeklog 2.2.2 regression testing, and the complete installation
and upgrade checks are still required before declaring release compatibility.

## Deliverability improvements in 2.2.1

### Short click-tracking links

Older tracked links embedded a Base64-encoded destination URL. New campaigns use a short opaque token and store the destination server-side in `hello_links`.

This produces cleaner first-party links and prevents newly generated tracked links from acting as arbitrary open redirectors.

Transitional support remains for links already sent by Hello 2.2.0. Legacy Base64 links can still redirect to external destinations when the URL is found in the stored content of the referenced historical campaign. Same-site destinations remain accepted as a conservative fallback, preserving old emails without restoring an arbitrary open redirect.

### HTML and plain-text alternatives

On Geeklog versions exposing the modern mail class, Hello supplies both HTML and plain-text bodies.

### SMTP-safe HTML formatting

Hello inserts transport-friendly line breaks between HTML tags to reduce the risk of extremely long SMTP lines being folded inside URLs or attributes.

### Optional open and click tracking

Administrators can independently enable or disable click tracking and open tracking.

Disabling click tracking keeps direct destination URLs. Disabling open tracking removes the 1×1 tracking pixel.

### Unsubscribe headers

Real campaigns include `List-Unsubscribe` and `List-Unsubscribe-Post: List-Unsubscribe=One-Click`.

RFC 8058 POST requests can unsubscribe directly. A normal browser GET displays a confirmation page first so link scanners do not unsubscribe users merely by following a URL.

Administrative bulk newsletters always include a visible unsubscribe link.

## Administrator test mode

Test messages are sent to the **currently logged-in administrator**, not to a hard-coded UID.

Test subjects are prefixed with `[TEST]`.

The test message includes an active **Unsubscribe (Test)** / **Se désinscrire (Test)** link. The administrator can test the entire flow:

1. open the simulated unsubscribe page;
2. review the warning that the action is a test;
3. confirm the simulated unsubscribe;
4. review the simulated success message;
5. click the resubscribe button;
6. review the simulated resubscribe success message.

Test mode does **not** change `emailfromadmin`, subscriber preferences or unsubscribe statistics.

Test emails also exercise the real `track.php` and `click.php` endpoints. Open and click events are stored only as isolated administrator test markers, never in campaign statistics. Digest tests and campaign tests have separate status panels: send a test, open it, click a normal tracked link, then reload the relevant Hello administration page to confirm both trackers.

## Queue and throttling

Hello separates campaign creation from delivery.

Two settings have different purposes:

- **Messages per execution** controls how many queued messages one invocation processes.
- **Strict hourly maximum limit** caps successful sends during an hour.

Queued recipients are selected by ascending UID and then by queue creation time. The main administrator account, commonly UID 2, therefore receives a real campaign near the beginning when that account is an eligible recipient.

Queue-changing administration actions use POST requests protected by Geeklog CSRF tokens.

## Digest delivery policy for 2.3.0

### Editorial digest builder

The 2.3.0 development branch provides an editorial digest workflow. Administrators can choose the content start date, edit the subject and introduction, select individual content items, preview the selection, send an administrator test, and explicitly queue the real digest.

The last-digest boundary advances only after at least one real recipient has been queued. Preview and test operations do not advance it.

### Multi-source provider discovery

Stories use Hello's native adapter. Static Pages are consumed through Geeklog's shared Item Info contract.

Hello automatically discovers enabled editorial providers that expose both `plugin_getiteminfo_PLUGIN()` and a confirmed content-collection capability. Static Pages remains a core compatibility exception because supported Geeklog versions already expose its collection contract without the newer capability declaration.

Collection options such as `since`, `limit` and `order` are treated as provider-side optimizations. Hello does not require a provider to implement them: it re-applies the date boundary, descending date order and final result limit after normalization. This keeps older content.collection implementations usable without version-specific coupling.

Verified external providers are Documents, Maps, Videos, the updated Forum branches and MediaGallery. Newer provider versions can optimize collection calls directly; older compatible implementations may still participate when they expose a usable permission-aware collection. Store is intentionally deferred until its public-product contract is implemented. Tickets is intentionally excluded because it is private transactional user/administrator content rather than an editorial source.

Hello intentionally does not query external plugin tables directly.



Hello 2.3.0 separates content detection, digest preparation and live delivery.

The target default workflow is:

```text
detect new content
→ prepare digest draft
→ review/edit
→ preview or send administrator test
→ explicitly queue/send
```

A scheduled task may refresh digest candidates or prepare a draft, but it must not send a live digest automatically by default.

A future **automatic digest sending** option may be offered, but it must be:

- separate from queue processing;
- disabled by default;
- explicitly enabled by an administrator;
- clearly described as an unattended live-send option;
- based on the same rendering, recipient, throttling and unsubscribe rules as manual delivery.

The 2.3.0 digest editor is planned to expose the content-since date, subject, introduction, source selection and individual content selection before approval.

Digest unsubscribe is separated from the broader Geeklog `emailfromadmin` preference so that leaving the digest does not automatically opt a member out of unrelated Hello/admin mailings.

Hello 2.3.0 also introduces scoped subscription state plus an append-only subscription event history. Each subscription change can record the user, scope, action, source, related campaign/digest ID and timestamp, providing the basis for an administration manager that answers who unsubscribed, when and through which mechanism.

## Cron usage

`cron.php` is intentionally **command-line only**.

Example:

```bash
php /path/to/geeklog/plugins/hello/cron.php example.com
```

The optional domain argument is useful with Geeklog multisite installations where `HTTP_HOST` selects the site configuration.

Do not expose `cron.php` as a web endpoint.

## Security changes in 2.2.1

- Opaque server-side click destinations for new tracked links.
- Same-site validation for transitional 2.2.0 tracking URLs.
- CSRF protection for manual queue processing, pause, resume, stop and subscriber reset actions.
- `hello.edit` permission enforcement on Hello subscriber administration.
- SQL escaping of subscriber search input.
- HTML escaping of subscriber data displayed by the search interface.
- CLI-only cron execution.
- Development/diagnostic scripts removed from the release archive.
- Administrative bulk newsletters can no longer omit the unsubscribe link.
- No-cache headers on tracking endpoints.

## Installation

1. Back up the Geeklog database and files.
2. Download the Hello release ZIP.
3. Sign in to Geeklog as an administrator.
4. Open the **Plugins** administration page.
5. Upload the archive.
6. Complete the Hello installation.
7. Review the Hello configuration before sending a campaign.

## Upgrade to 2.2.1

1. Back up the site and database.
2. Upload the 2.2.1 archive using Geeklog's plugin upgrade mechanism.
3. Run the plugin upgrade.
4. Confirm that the `hello_links` table exists after the upgrade.
5. Review click/open tracking and throttling settings.
6. Send a test message and test simulated unsubscribe and resubscribe.
7. Send a small real campaign before a large mailing.

## Configuration guidance

### Messages per execution

This is the maximum number of queued messages processed by one run. It is not the hourly quota.

### Strict hourly maximum limit

This is the maximum number of successful messages Hello should send during one hour. Use `0` only when you intentionally want no Hello-level hourly limit and your mail provider permits it.

### Track clicks

When enabled, links use short first-party Hello tokens so clicks can be counted. When disabled, links remain direct.

### Track opens

When enabled, Hello appends a first-party 1×1 image. Open statistics remain approximate because clients may block, proxy or preload images.

## Mail-domain recommendations

Hello cannot replace normal domain and SMTP configuration. For newsletter delivery, configure and monitor:

- SPF;
- DKIM;
- DMARC;
- a stable From domain;
- SMTP/IP reputation;
- reasonable hourly volume;
- valid unsubscribe handling.

## Release hygiene

Development helpers such as `admin/test.php` and `fix_entities.php` are intentionally excluded from the 2.2.1 release archive.

## License and credits

Hello is distributed under the GNU General Public License as stated in the source files. Original author credits are preserved in source headers.

## Repository

https://github.com/hostellerie/hello

Use the repository issue tracker for bugs and compatibility reports. Include the Geeklog version, PHP version, mail backend and relevant error-log excerpt when reporting delivery problems.

### Administration workspace (2.3.0)

The dashboard (`admin/index.php`) is independent of the editorial digest (`admin/digest.php`). Use the Digest navigation entry to choose content sources, customize the message, preview, test and explicitly queue it. Help is available on `admin/help.php`; member lookup remains available from the dashboard. The Hello administration pages use the standard Geeklog layout API to retain left blocks, suppress right blocks and load a shared responsive stylesheet.

## Delivery diagnostics (2.3.0)

Use **Bounces** to review per-domain transport acceptances, immediate submission failures and reported rejection notifications. Acceptance is not inbox delivery; historical domain statistics are not reconstructed. Import asynchronous notifications using one line per `email | SMTP diagnostic`, with a stable batch reference to avoid double counting. Reports never modify subscriptions. Only use the separate confirmed-invalid-address form for permanent mailbox failures.

The queue defaults to 60 attempts per recipient domain per rolling hour and a 60-minute cooldown after three observed spam, policy, temporary or submission failures within one hour. These settings are configurable in Bounces; zero disables each corresponding guardrail. Other eligible domains continue in ascending UID order. Immediate submission failures are deferred for one hour. Remote SMTP rejections after local acceptance require manual notification import; Geeklog's boolean mail API cannot provide detailed SMTP responses or confirm final delivery.

Digest and group test forms accept a custom destination. Tests remain outside campaign delivery statistics and include isolated simulated unsubscribe headers. Never use a real campaign link when reporting a test as a false positive.

### Targeted recovery

Open an original campaign and choose **Retry rejected recipients**. Import normalized SMTP reports (`email | 550 spam detected` or a Postfix recipient line), review the eligible recipients and explicitly approve the recovery. The new campaign uses its own ID and tracking statistics; it does not advance the digest history. Original per-recipient message bodies are archived for up to 90 days starting with this version. Old campaigns without a snapshot cannot be faithfully recovered. Recipients must still have the same email address, an active account and the applicable subscription, checked again before submission. The administrator must verify that original content remains appropriate, including any permission changes. A recipient may only be staged once per original campaign; no automatic resubmission of remote rejections occurs.

### Editorial digests

Manual digests use a common editorial selection, respecting individual access rights, explicit article-email opt-outs and digest unsubscriptions. The optional **Promote restricted articles** checkbox authorizes sharing only the selected Geeklog article titles and links with otherwise unauthorized subscribers; private excerpts and images are not included. Campaign details archive the administrator's editorial preview and offer recipient diagnostics by UID and article ID. Individual message archives are available for up to 90 days; current access checks are not historical proof of eligibility. SMTP acceptance is not proof of inbox delivery.

## Hello 2.3.1 — domain filtering

In Geeklog Administration > Configuration > Hello, enter suspended domains (for example `free.fr`) separated by spaces, commas or semicolons. Empty means no administrative suspension. Matching is case-insensitive and exact; subdomains and similar names are not implicitly blocked.

Existing queued messages to suspended domains stay pending without transport attempts, delivery failures or quota consumption. New campaigns, digests and targeted retries omit suspended recipients; nothing is queued retroactively for them. Campaign and digest forms also allow excluding or including specific domains, with global suspension taking precedence. Review the recipient counts before confirming. Digest counts describe the domain-eligible audience; content permissions and preferences can reduce the actual generated messages.

To reactivate a domain, remove it from the configuration. Previously queued messages become eligible for normal processing, subject to existing delivery guardrails. Review old queued campaigns first if their content may be outdated. No subscriptions are changed. Upgrade from 2.3.0 through the standard Geeklog plugin upgrade procedure; the new setting defaults to empty.
