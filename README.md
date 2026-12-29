# Sable Health Native

Version 0.4.0 — SH-N2 history and familiar interaction candidate. See [SH-N2](docs/SH_N2.md) for scope, bounds and new-head acceptance. SH-N1.1 was merged in PR #2 after owner Titan 2 acceptance; [SH-N1.1](docs/SH_N11.md) and [SH-N1](docs/SH_N1.md) retain the implementation history. New source requires its own build and acceptance.

Device acceptance is on hold after an owner-reported full reboot during opening/page navigation. A closed-network-reply read defect is being corrected and qualified independently; it is not an established reboot cause. Keep the native preview closed pending incident review.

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

## History and layout
Trends → Explore history opens 7/30/90-day browsing for thirteen verified provider mappings. Previous day, Next day and Today change the window end date, up to 365 days back. Sleep uses the wake date; SpO₂ retains its provider UTC date. Select a point by touch or focused Left/Right/Home/End to read its date, value and availability. Missing days break the line; a real zero remains a reading. Multiple temperature variations stay text with no invented graph value. The two familiar seven-day overview graphs remain in Trends.

Settings offers four distinct dashboard widgets, Up/Down ordering, supported Text/Visual styles, Save/Cancel/Defaults and Help. Theme and saved layout survive restart in a private non-health preferences file. Demo, dates, records, origins and Google sessions are never saved. Visual sleep uses reported disjoint stage totals, not stage chronology. A verified live step goal is not available, so its progress example remains Demo-only. Unsupported metrics show availability rather than a derived score.

Tab/Shift+Tab traverses controls; Space and Return/Enter activate them. Back/XF86Back, Alt+Left and Escape close a focused dropdown first. History returns to Trends; Help returns to its unsaved Settings draft. Primary pages return to Dashboard. At Dashboard the shell controls its root behavior.

SH-N1.1 owner acceptance covered repeated sync, date switching, Demo origin hiding and disconnect clearing on Titan 2. It does not establish SH-N2 phone acceptance, upstream completeness, exact hardware identity, cross-device readiness or native OS integration. This candidate remains independently built; final native installation is SH-N6.
