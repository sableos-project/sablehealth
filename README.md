# Sable Health Native

Version 0.2.1 — SH-N1.1 source-provenance and daily-sync candidate. Current qualification and remaining acceptance are in [SH-N1.1](docs/SH_N11.md); [SH-N1](docs/SH_N1.md) retains the implementation history.

Independent Rust/Qt/QML viewer for Google Health v4. Native account controls load read-only activity, sleep and vital summaries for the selected record date (Today by default). The twenty-widget catalog includes explicit unavailable states where no verified provider field exists. Synthetic Demo data is opt-in and never fills missing live fields.

## Build
Run `bash tools/preflight.sh` on an Ubuntu development host with the dependencies in .github/workflows/quality.yml.

## Connect in the native application
Enable Google Health API in your Google Cloud project and create a Desktop app OAuth client. Configure External consent with your personal account as a test user when appropriate. Keep the downloaded client JSON outside this checkout.

Start `./build/sablehealth`, open Sources and choose Connect Google Health. An inline client-file section opens in Sources, prefilled with `Documents/SableHealth/google-health-desktop.json` under your own home directory. Use that saved file or edit its absolute path, then choose Continue to Google and approve Google's three read-only scopes in the system browser. Cancel or Back closes the section without starting authorization; Back again returns Sources to Dashboard. No separate system file picker is needed. Today loads automatically; Sources offers Today and Yesterday. Sleep is assigned to its provider-local wake date, while today's activity is a day in progress. Sync now and Disconnect are in Sources. While open, the app refreshes every 30 minutes. Browser cancellation, scope loss or expiry stops the session; reconnect explicitly. Closing the app clears all credentials and health records. No Python launcher is needed for normal use.

Starting authorization leaves Demo immediately so connection errors remain visible. After token exchange, a bounded HTTPS users/me/identity read verifies that the account is linked to Google Health before Connected or health-data reads. The identity is validated and discarded; no user ID is logged or persisted. An unlinked account is directed to link its personal account in the Google Health mobile app. Existing three read-only scopes suffice; no profile/write scope is added.

Sources automatically lists Google-reported record origins and checked-record counts. Sleep lists individual records separately, without adding durations together. A combined summary receives a source label only when Google supplies a matching record name and identical content; otherwise its origin stays unreported. Apple Health is an upload platform, not proof of an Apple Watch; Fitbit alone does not prove a particular tracker. No source selection or extra account setup is added.

The developer-only Python launcher is retained as a qualification reference, not the product account flow. Client JSON and tokens never belong in GitHub or diagnostics. Google Account permissions controls remote grant revocation; Disconnect clears this app's local session.

For the owner Titan 2 qualification, tools/provision_google_client.py accepts the client JSON only through stdin. Its --stage action streams it over the existing verified SSH route into the phone user's private Documents/SableHealth folder. It does not save a host copy, print credentials, overwrite a different existing client, start authorization or read health data. Without --stage it validates only. This development helper is separate from normal in-app Connect and the future 1.0 OS onboarding.

Available mappings include steps, daily average heart rate, sleep duration/stage summaries/schedule, resting heart rate, HRV, moderate+vigorous active minutes, distance, total calories, exercise count, daily respiratory rate, daily SpO₂, temperature difference, VO2 max and fetch time. The 20-widget catalog is retained. Unsupported or absent fields stay missing. Seven complete daily step/resting-heart-rate values enable history. The legacy illustrative heart-rate-band calculator is ported with golden-vector tests; no maximum is guessed.

## Where builds happen
GitHub Actions on Ubuntu 24.04 builds and tests the independent Linux x86_64 executable. The workflow stages a development bundle; it is not an ARM64 phone package. Local Linux can run the same CMake/preflight commands. A macOS Qt/Rust developer build is possible from this source but is not qualified by the Linux CI results.

On ai-g732, `python3 tools/docker_build.py --output /srv/sable-build/sablehealth --build` cross-builds an ARM64 Alpine/musl development bundle using the existing SableOS-native SDK. The default is the owner's immutable `sable-q25-shell` image ID. The command needs a clean Git checkout, writes a fresh output directory and records the source/image/toolchain identities. Without `--build`, it only inspects and prints the plan. See [Docker build instructions](packaging/README.md) for the exact setup and receipts.

The independent app build does not invoke the Q25 OS builder or Titan 2 modem/system/image/update commands. SableOS-native launcher, permissions, signing, installation and rollback remain a separate 1.0 integration review. Target compilation does not establish runtime acceptance on Q25, Titan 2 or Pixel 7.

[Architecture](docs/ARCHITECTURE.md) · [SH-N1 delivery and acceptance](docs/SH_N1.md) · [Security](SECURITY.md) · [Design](docs/DESIGN_CONTRACT.md)

The historical Android repositories and SableOS-native remain separate. Owner alone merges and installs. Apache-2.0.

## SH-N1 phone UI correction
The Titan 2 review identified light selectors inside dark Settings and an unhandled native Back key. Standard controls and popups now inherit the app's selected palette. Back/XF86Back, Alt+Left and Escape close the widget popup first, then return a secondary screen to Dashboard. At Dashboard, the shell may return to Frames; this app does not request process exit. Window titles include the current page so the native shell can observe navigation.

Tab/Shift+Tab moves focus; Space and Return/Enter activate buttons. Settings scrolls focused controls into view. Enable Settings → Data mode → Demo to inspect synthetic seven-day graphs in Move, Vitals and Trends. Live graphs use provider labels and scale to their seven observed values. Host UI tests exercise real Qt keys, palettes, popups, focus and synthetic graph rendering; physical retesting is still required for this revision.

Refresh correction: one bounded native read transport schedules at most three HTTPS requests at once. A single seven-day range read per graph replaces the per-day loops. The original 8-second per-request and 45-second total upper limits remain; cancellation reaches active requests. Errors use fixed diagnostics (timeout, time limit, network, HTTP status or unsupported response), never server messages. Same-day previously successful values/graphs can be retained after a failed read and are visibly marked previous; confirmed-empty responses and date changes clear them. No persistent cache or automatic error retries.

Owner phone observations after the wake-date correction show live sleep, daily vitals and both seven-day graphs. A refresh completed below its deadline with Partial sync; temperature still failed validation. The follow-up formats stage totals as compact human-readable hours/minutes. It does not invent a chronological sleep graph. Temperature now distinguishes absent optional baseline, invalid fields/difference, multiple daily records and wrong record date without exposing payloads. The live temperature cause and exact Apple/Fitbit attribution remain unqualified.

Temperature multi-record correction: multiple returned rows no longer require a source setting. Each row is validated against the selected date and its own provider baseline. Distinct normalized variations are shown together in stable numeric order, with the total record count and unavailable-baseline count. Up to four values are shown, with an explicit count of additional variations. No average, representative record, cross-record baseline, device label or extra request is invented. A valid multi-record response is not itself a partial-sync failure; malformed, wrong-date or out-of-range rows still hold the category.

Account-verification recovery: after browser approval, the app now distinguishes token exchange from Google Health verification and shows a fixed HTTP/network/response reason if verification fails. Google identity validation remains mandatory before any health read. The existing three read-only scopes suffice; no broader permission is requested. One temporary identity GET failure may retry once after 500 ms within the original authorization deadline and candidate-token expiry. Explicit denials, rate limits, Retry-After responses, malformed/oversized identity data, TLS failures and token POSTs are not retried. The actual owner failure cause remains unknown until its detailed caption is observed.

Identity timeout follow-up: account verification now uses fresh verified-HTTPS/HTTP1 connections with a 30-second hard deadline per attempt, capped by the original authorization deadline and token expiry. At most two attempts are made. Token exchange and data-read bounds are unchanged. A remaining timeout reports only the last observed transport signal, attempt and elapsed seconds. No curl runtime dependency or new setting is added. Real authenticated Google verification on the new head remains pending.

The owner observed successful Google connection and a completed sync with populated pages on Titan 2 after the 17a92df0174a delivery on 2026-12-28. That observation applies to the prior recovery run. This 0.2.1 candidate adds provenance and requires its own owner build and review; repeated refresh, date switching, device identity and complete upstream parity remain separately qualified.
