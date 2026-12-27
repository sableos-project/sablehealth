# Sable Health Native

Version 0.2.0 — SH-N1 implementation candidate. Qualification status is recorded in docs/SH_N1.md.

Independent Rust/Qt/QML viewer for Google Health v4. Native account controls load read-only activity, sleep and vital summaries for the last completed host-calendar day. The twenty-widget catalog includes explicit unavailable states where no verified provider field exists. Synthetic Demo data is opt-in and never fills missing live fields.

## Build
Run `bash tools/preflight.sh` on an Ubuntu development host with the dependencies in .github/workflows/quality.yml.

## Connect in the native application
Enable Google Health API in your Google Cloud project and create a Desktop app OAuth client. Configure External consent with your personal account as a test user when appropriate. Keep the downloaded client JSON outside this checkout.

Start `./build/sablehealth`, open Sources and choose Connect Google Health. Select your client JSON and approve Google's three read-only scopes in the system browser. The last completed host-calendar day loads automatically. Refresh and Disconnect are in Sources. While open, the app refreshes every 30 minutes. Browser cancellation, scope loss or expiry stops the session; reconnect explicitly. Closing the app clears all credentials and health records. No Python launcher is needed for normal use.

The developer-only Python launcher is retained as a qualification reference, not the product account flow. Client JSON and tokens never belong in GitHub or diagnostics. Google Account permissions controls remote grant revocation; Disconnect clears this app's local session.

Available mappings include steps, daily average heart rate, sleep duration/stage summaries/schedule, resting heart rate, HRV, moderate+vigorous active minutes, distance, total calories, exercise count, daily respiratory rate, daily SpO₂, temperature difference, VO2 max and fetch time. The 20-widget catalog is retained. Unsupported or absent fields stay missing. Seven complete daily step/resting-heart-rate values enable history. The legacy illustrative heart-rate-band calculator is ported with golden-vector tests; no maximum is guessed.

## Where builds happen
GitHub Actions on Ubuntu 24.04 builds and tests the independent Linux x86_64 executable. The workflow stages a development bundle; it is not an ARM64 phone package. Local Linux can run the same CMake/preflight commands. A macOS Qt/Rust developer build is possible from this source but is not qualified by the Linux CI results.

On ai-g732, `python3 tools/docker_build.py --output /srv/sable-build/sablehealth --build` cross-builds an ARM64 Alpine/musl development bundle using the existing SableOS-native SDK. The default is the owner's immutable `sable-q25-shell` image ID. The command needs a clean Git checkout, writes a fresh output directory and records the source/image/toolchain identities. Without `--build`, it only inspects and prints the plan. See [Docker build instructions](packaging/README.md) for the exact setup and receipts.

The independent app build does not invoke the Q25 OS builder or Titan 2 modem/system/image/update commands. SableOS-native launcher, permissions, signing, installation and rollback remain a separate 1.0 integration review. Target compilation does not establish runtime acceptance on Q25, Titan 2 or Pixel 7.

[Architecture](docs/ARCHITECTURE.md) · [SH-N1 delivery and acceptance](docs/SH_N1.md) · [Security](SECURITY.md) · [Design](docs/DESIGN_CONTRACT.md)

The historical Android repositories and SableOS-native remain separate. Owner alone merges and installs. Apache-2.0.
