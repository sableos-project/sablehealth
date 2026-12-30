# Sable Health Native

Version 0.6.0 SH-N3 — Android-informed UI, reported sleep chronology and automated native QA. Independent Rust/Qt/QML app; no OS or Android repository changes. PR #3 is merged; SH-N3 is a new candidate and has independent gates. The reboot investigation is parked at the owner's request; no reboot fix or phone stability claim is made. Exact-head CI and physical review remain separate.

## Connect once, then reopen

Open Sable Health → Sources → Connect Google Health. If the existing Desktop client file is staged under Documents/SableHealth/google-health-desktop.json it is reused; otherwise Sources provides the existing inline client-file setup. Approve the same three read-only scopes once in the system browser. No embedded login, new account, wearable pairing or second bridge is required.

The verified refresh credential is kept in the system Secret Service keyring. Reopening the app silently obtains a fresh access token, rechecks the linked Google Health profile and loads live records. Access tokens renew before expiry while the app is open. The browser is opened only by an explicit Connect action. Locked/unavailable keyrings and temporary network failures offer Retry connection without browser approval. There is no plaintext credential fallback. The developer --check-keyring command reports fixed availability only, without reading a credential.

Google can revoke or expire a refresh token. External OAuth projects in Testing generally receive seven-day refresh tokens for these scopes; the app cannot override Google's policy. A revoked grant is cleared and requires explicit approval again. The request is offline access, not a new health-data permission. Source: https://developers.google.com/identity/protocols/oauth2#expiration.

Disconnect clears current readings and disables automatic reconnection before removing the keyring item. A locked keyring can defer item cleanup; the local policy file contains only opt-in state. Closing/updating the app preserves the connection. Measurements, origins and history remain session-only; offline health storage remains a later milestone.

## Live displays

The product remains live-only. Tests use separate synthetic fixtures. Connect, Sync now and Disconnect (with confirmation) reside in Sources. Pull down at the top of Dashboard, Sleep, Move, Vitals, Trends or History; R uses the same guarded refresh. Today/Yesterday are viewing choices, not extra sync controls. The dashboard keeps the four-slot layout with per-widget Graph/Text. Steps Graph uses actual daily steps and an optional goal (No goal by default). Sleep Graph uses provider-reported ordered stage periods; totals-only responses are explicitly not chronology. Full Sleep exposes Timeline, Donut, Stacked and Text, with a period journal and separate record choices. History remains outside Dashboard.

Missing readings stay missing. Source labels are Google's reported upload origins, not independently verified wearable identity. Unsupported scores are not fabricated. The manual heart-rate illustration has been removed from the live activity page. US units remain the default. No personal values, credentials, screenshots or provider names belong in public diagnostics.

## SH-N3 R3 keyring compatibility

Titan 2 returned a plain-text MIME classification for the existing JSON credential despite successful keyring lookup and retrieval. The reader accepts only JSON MIME or a bounded plain-text/UTF-8 MIME variant containing a JSON object. The credential schema, exact scope and linked-profile checks are unchanged; writes still use application/json. Closing or updating requires no manual keyring changes. Actual live acceptance remains pending on this correction.

## SH-N3 R4 shared sync (pending acceptance)

One selected-date sync feeds Dashboard, Sleep, Move, Vitals, Trends and Sources. Today/Yesterday select or automatically load that date, with completed results reused in memory during the active session. No screen requires a separate refresh. Daily/overview data appears before slower origin and optional history phases finish; Sources reports checked-category counts and fixed partial-read reasons. See SH_N3.md for the bounded phase deadlines and the unresolved device-reboot acceptance hold.

## Development

Run bash tools/preflight.sh with the dependencies in .github/workflows/quality.yml. Credential-store tests run against a synthetic Secret Service on a private D-Bus session, including real wire serialization and locked/error paths. Host tests and images are synthetic-only and are not physical acceptance. Secret Service calls run on a serialized worker, with bounded D-Bus deadlines; generation cancellation prevents old completions from reactivating a disconnected account.

## Where builds happen
GitHub Actions on Ubuntu 24.04 builds and tests the independent Linux x86_64 executable. The workflow stages a development bundle; it is not an ARM64 phone package. Local Linux can run the same CMake/preflight commands. A macOS Qt/Rust developer build is possible from this source but is not qualified by the Linux CI results.

On ai-g732, the SH-N3 R4 ZIP runner resolves the owner-observed local `sable-q25-shell:latest` tag once, verifies its immutable image identity and Qt 6.12.1 layout, then uses `tools/docker_build.py` to cross-build an ARM64 Alpine/musl development bundle. No SDK image is pulled, rebuilt or retagged. The command needs a clean Git checkout, writes a fresh output directory and records the source/image/toolchain identities. Without `--build`, it only inspects and prints the plan. See [Docker build instructions](packaging/README.md) for the exact setup and receipts.

The independent app build does not invoke the Q25 OS builder or Titan 2 modem/system/image/update commands. SableOS-native launcher, permissions, signing, installation and rollback remain a separate 1.0 integration review. Target compilation does not establish runtime acceptance on Q25, Titan 2 or Pixel 7.

[SH-N3 scope and QA](docs/SH_N3.md) · [Architecture](docs/ARCHITECTURE.md) · [SH-N1 delivery and acceptance](docs/SH_N1.md) · [Security](SECURITY.md) · [Design](docs/DESIGN_CONTRACT.md)

The historical Android repositories and SableOS-native remain separate. Owner alone merges and installs. Apache-2.0.

## History and layout
Trends → Explore history opens 7/30/90-day browsing for thirteen verified provider mappings. Previous day, Next day and Today change the window end date, up to 365 days back. Sleep uses the wake date; SpO₂ retains its provider UTC date. Select a point by touch or focused Left/Right/Home/End to read its date, value and availability. Missing days break the line; a real zero remains a reading. Multiple temperature variations stay text with no invented graph value. Valid skin-temperature records outside the selected date/window are excluded with an explicit diagnostic; no matching record returned is unavailable, not zero. The two familiar seven-day overview graphs remain in Trends.

Settings offers four distinct dashboard widgets, Up/Down ordering, supported Graph/Text styles, Save/Cancel/Defaults, Methods & Sources, Help and an optional daily step goal. Theme, goal and saved layout survive restart in a private non-health preferences file. Dates, records and origins are not saved offline. Google refresh credentials live only in the system keyring. Sleep chronology is shown only when Google supplies valid individual intervals. Steps Graph never guesses a target or invents hourly data. Unsupported metrics show availability rather than a derived score.

Tab/Shift+Tab traverses controls; Space and Return/Enter activate them. Back/XF86Back, Alt+Left and Escape close a focused dropdown first. History returns to Trends; Help returns to its unsaved Settings draft. Primary pages return to Dashboard. At Dashboard the shell controls its root behavior.

SH-N1.1 owner acceptance covered repeated sync, date switching, Demo origin hiding and disconnect clearing on Titan 2. It does not establish SH-N2 phone acceptance, upstream completeness, exact hardware identity, cross-device readiness or native OS integration. This candidate remains independently built; final native installation is SH-N6.
