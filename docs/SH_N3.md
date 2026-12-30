# SH-N3 — familiar Sable Health UI and automated native review

Version 0.6.0, exact baseline PR #3 merge `c81731f39f6a46a763ec5f2c2b8de8c37a857b5d`, tree `02f3a5a991762fb74854e7835de3403606015a75`. Owner-approved design, not a qualified release. Independent native repository only. No PR or CI until the owner validates the ZIP on ai-g732 and Titan 2.

## UI and provider behavior

| Area | Contract |
|---|---|
| Dashboard | Two hero cards, wide Sleep stages, compact fourth; four distinct saved slots; Graph/Text for Steps and Sleep stages. No history card. Actual daily step progress only when a goal is selected (Android's 0/2k/4k/6k/8k/10k/12k/15k choices). |
| Sleep | Main duration/stages/schedule/respiratory record, real chronological strip and transition lanes where stages are present; Timeline/Donut/Stacked and Text; individual period journal (24 per page), exact record choices. Individual records do not inherit primary metrics; when only totals exist, show those as totals. |
| Move, Vitals, Trends | Existing real daily metrics and supported history, US distance. Trends Graph/Text and History entry; no new unsupported health metrics. |
| History | 7/30/90-day existing windows, up to 365 days back; Graph/Text, explicit dates, units, null gaps and multiple variations. |
| Sources | Sole Connect/Retry, Sync now and confirmed Disconnect actions. No duplicate Today/Yesterday controls. Automatic restoration and refresh remain. |
| Refresh | View date is independent of connection controls. At the top of each data viewport, pull past the threshold and release; R is the non-touch equivalent. Both use the existing busy/connected-guarded reader. Date/window change remains an automatic read. |
| Settings | Saved light/dark/system, layout/presentation, daily goal, Methods & Sources and Help; 48 logical-unit controls, popup-first Back. |

Google Health's [sleep stage schema](https://developers.google.com/health/reference/rest/v4/users.dataTypes.dataPoints) includes start/end timestamp and offset plus a type. Physical instants define elapsed geometry including DST; labels use provider civil time. Sort intervals; reject overlap, invalid/missing times, out-of-session intervals and excessively large lists. Unreported gaps stay blank/explicit in distribution; ASLEEP/RESTLESS and unfamiliar classifications are not misrepresented as Deep/REM. Short-awakening/out-of-bed arrays are not mixed in or double-counted. No estimation from totals; missing chronology may differ by provider. Sleep efficiency from Android was reviewed; time-in-bed semantics are not established by the current Google read, so no invented efficiency or proprietary readiness score is introduced. No intraday steps are requested; a no-goal daily Steps widget is text-only. Neither requires a new connection.

No offline cache, bridge, wearable integration or new scope. A failed same-day read can retain only previously valid primary timeline marked stale; date switch, deny/disconnect clears it. A new successful totals-only response replaces old chronology. Privacy and source matching are unchanged.

## Android test reuse

Reference: [Android tests](https://github.com/aimindseye/sablehealth/tree/main/tests), [Android testing methodology](https://github.com/aimindseye/sablehealth/blob/main/docs/ANDROID_TESTING_METHODOLOGY.md), Android M21NativeViewportTest and M21RenderedFrame under app/src/androidTest. Reviewed nine Python test files: ci_change_scope, m1a_contracts, m1b0_preflight, mobsf_policy, new_code_coverage, release_script, release_verifier, sai1_dispatch, titan2_screenshot. APK/Gradle/MobSF/ADB scripts cannot be executed against an Alpine Qt program. Reuse the exact-identity, viewport, input, stable-frame, privacy and evidence contracts, not Android task/driver assumptions.

| Android coverage | Native automated mapping |
|---|---|
| Logical square/tall, dark/light, stable rendered frames | Existing QtTest suite (411x411, 549x549, 432x960) extended with repeat frame equality and all-screen routes. |
| Dashboard graph/text and configuration, missing data | Existing layout/appearance/focus/empty tests; new goal progression and no guessed graph, chronology graph/text and selection tests. |
| Sleep stage timeline, efficiency, separate records | New provider/parser validation including DST, malformed/overlap/gap, raw-record isolation; native stage graph modes and journal. Efficiency deliberately unavailable without validated time-in-bed. |
| Sources and Settings; keyboard and Back | Existing connector/client and selector tests; one refresh target, explicit disconnected states, confirmation and keyboard route. |
| Titan 2 screenshot helper | Same native test-only QML is cross-compiled and launched on Titan 2: isolated offscreen QtTest suite with synthetic data, then Wayland rendered screen route. Captures app frames only, not system screenshots or live account screens. |
| Release/security/static/coverage/CI | Existing native Git/Python/Rust/Qt/Sonar pipeline retained, no lowered gates. |

A separate native QA binary uses actual application QML and fake account/reader, not production demo data. The target SDK also stages model, Google reader and history tests outside usr/bin. Owner launcher checks exact SDK, source, archive, target hardware and existing host key. Tests use isolated HOME/config and disabled real D-Bus; screenshots contain invented records. Wayland render checks are not a physical finger test nor proof of visual parity; manual review of dozens of screens isn't required. Real API, keyring and user touch remain owner-only.

## R3 credential compatibility correction

R2 exact owner build and all eight synthetic groups succeeded with 116 validated frames and 24 Wayland receipts. Live preview showed saved connection unavailable. The owner diagnostic then confirmed a single unlocked item, successful OpenSession/GetSecret, matching session, empty parameters and bounded nonempty value; MIME classification was TEXT_PLAIN rather than application/json. R3 narrowly accepts plain-text UTF-8 JSON envelopes while preserving the existing account validation, keyring-only storage, scopes and writes. No device-specific branch, migration, credential deletion or new consent is prescribed. Genuine invalid or revoked authorization still follows the existing account policy.

R3 stages the existing native-account and credential-store regression executables in the developer archive. Credential-store tests use a private D-Bus session and a synthetic service; account tests use fake network replies. The existing eight target QA groups must pass again for the new source. Source identity, exact prior evidence and SDK compatibility are checked before build; actual R3 execution and hosted CI are pending. No live screenshots are exported.

## Owner gates

See ZIP instructions: apply exact patch in a fresh detached worktree, build with the existing pinned image, run native target QA and collect a synthetic-only archive, launch live preview. Hosted CI/quality/security gates remain after owner validation. If installed device Qt Test runtime is unavailable, report HOLD, do not install packages or claim the test passed. The existing preview remains test-only and temporary.

Minimal live checks once: reopening gets data without new browser (or reports genuine provider reauthorization); pull once on a live data page and compare status; verify one actual sleep timeline or explicit totals-only fallback; confirm Sources controls without disconnecting an otherwise good grant. Disconnect clearing is covered by isolated automated tests; if intentionally testing real Disconnect, expect new approval. No live account details, actual health values or screenshots should enter the returned evidence. No permanent installation, system update or compositor change.
