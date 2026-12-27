# Architecture and isolation

SH-N0: Rust static library -> narrow C ABI -> Qt QObject singleton -> QML controls. The app builds and launches independently; QML root HealthApp can later be wrapped by the SableOS app loader after an explicit integration review. Main.qml is the standalone preview window. Manifest describes intended app identity; it is not yet installed, accepted or permission-tested by the shell. Rust returns static UTF-8 string pointers (borrowed, never freed by C++), bounded i32 indices and boolean values. All source samples are synthetic; the absence path returns missing indicators, never zeros. No dependency or credential.

SableOS-native 1.0 integration: pin the exact independent release commit and package immutable bytes; evaluate Qt shell module/import naming, shared controls, sandbox policy, application identity, launcher discovery, lifecycle, native aarch64 cross-build, and per-device install/rollback in a separate draft PR. No OS repository mutation now. Avoid model-name branches; use width, font and input capability.

N1+ anticipated components: read-only Google Health client, system browser authorization, provider coverage and freshness, bounded reconciliation, encrypted local storage, one-shot OS-managed synchronization. The Rust core remains authoritative; the QML UI does not perform access or analytics. Data availability, Apple Watch attribution, and Fitbit attribution need actual API observations. The OS may freeze UI; don't rely on QML timers for background sync.

Source references: [legacy Android](https://github.com/aimindseye/sablehealth/tree/6b8dac2d972c27ec8d9df4955b7ccd430f359f3b), [bridge research](https://github.com/aimindseye/sablehealth-bridge/tree/8464b81ff41e8bf2dc3a25504bf3be15ec00fc4b), [native Games build example](https://github.com/sableos-project/sableos-native/blob/main/apps/games/CMakeLists.txt), [native architecture](https://github.com/sableos-project/sableos-native/blob/main/sable/docs/ARCHITECTURE.md). Native Games is not the Android SableGames repo. No code copied.

## SH-N1
Native Sources controls → Qt system-browser OAuth with PKCE → session-only bearer → bounded Qt HTTPS/JSON adapter → Rust metric catalog and normalization → HealthModel → existing QML.

Rust owns field mappings, limits, units and ported analytics. Qt owns operating-system/browser/network event handling. No token crosses the QML boundary. QtConcurrent keeps the UI responsive; generation invalidation and cancellation prevent disconnected reads from reappearing. The 30-minute timer refreshes an active process and is not an OS background job. See SH_N1.md for exact metrics, missing-data policies, live acceptance and build boundaries.

The standalone ARM64 build reuses ai-g732's immutable SableOS-native Docker SDK image. It mounts this app's clean source read-only and one fresh work directory, without mounting the OS checkout or calling OS build/flash scripts. The SDK supplies a matching Alpine Rust/target pair and host/target Qt tools. A successful cross-build establishes compilation and ELF ABI only; shell integration and each phone's runtime acceptance remain separately reviewed.
