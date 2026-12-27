# Sable Health Native

Version 0.1.0 — SH-N0 foundation candidate, **not a live-health or device-qualified release**.

Independent Rust/Qt/QML first-party SableOS-native wellness viewer. Planned sole provider is Google Health (read-only); Apple Watch and Fitbit data are available only to the extent verified by that API. No separate Bridge, Android Health Connect, or direct wearable integrations. Legacy Android repositories remain reference-only.

## Run on a development host

Requirements: Linux with GCC, CMake 3.21+, Qt 6.4+ Core/Gui/Qml/Quick/QuickControls2/Test and QML runtime/development modules, rustup and Python 3.11+. Install the pinned Rust toolchain from rust-toolchain.toml. See [build and test instructions](docs/BUILD_AND_ACCEPTANCE.md).

```sh
bash tools/preflight.sh
./build/sablehealth
```

Dashboard opens with no records. Settings → Demo selects synthetic samples (no external calls). Choose four distinct Dashboard widgets from a 20-item catalog, Save, or Cancel. Appearance and widget choices are session-only at N0. Sources describes the pending Google Health integration. The primary views preserve the legacy Dashboard/Sleep/Move/Vitals/Trends information model. The desktop host is a preview; no SableOS-native image or package is modified.

## Engineering

- [Architecture](docs/ARCHITECTURE.md)
- [Design contract](docs/DESIGN_CONTRACT.md)
- [Roadmap](docs/ROADMAP.md)
- [Build and acceptance](docs/BUILD_AND_ACCEPTANCE.md)
- [Security](SECURITY.md)
- [Contributor engineering policy](AGENTS.md)

Apache-2.0 original implementation. Reference design from the owner's prior Sable Health app; no Android implementation code or third-party icons copied. Owner alone merges/release-signs/deploys.
