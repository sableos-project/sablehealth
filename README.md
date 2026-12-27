# Sable Health Native

Version 0.2.0 — SH-N1 implementation candidate. Qualification status is recorded in docs/SH_N1.md.

Independent Rust/Qt/QML viewer for Google Health v4. Read-only access is implemented for the last completed local calendar day: reconciled steps, distance (US miles), daily average heart rate and primary sleep duration. The existing twenty-widget catalog is retained; other measurements remain unavailable. Synthetic Demo data is opt-in and never fills missing live fields.

## Build
Run `bash tools/preflight.sh` on an Ubuntu development host with the dependencies in .github/workflows/quality.yml.

## Owner Google account session
Enable Google Health API in your Google Cloud project and create a Desktop app OAuth client. Configure External consent with your personal account as a test user when appropriate. Keep the downloaded client JSON outside this checkout. Never upload it, access tokens or health records.

Run:
```sh
python3 tools/authorize_google.py --client /private/path/client.json --app build/sablehealth
```

The launcher shows a system-browser consent flow with PKCE and a loopback callback. It requests only activity, health metrics and sleep read scopes. Tokens cross an anonymous stdin pipe into the native app and are never saved or printed. The app reads the selected day once, then releases the token. Sources → Clear session removes the displayed summary; closing the app clears all records. Repeat the launcher to refresh. Revoking the grant is available through your Google Account permissions page.

This developer launcher is an interim native authorization entry point. In-app Connect/Refresh and secure long-lived authorization remain pending. No background sync, encrypted offline history or analytics migration is claimed in this candidate.

[Architecture](docs/ARCHITECTURE.md) · [SH-N1 delivery and acceptance](docs/SH_N1.md) · [Security](SECURITY.md) · [Design](docs/DESIGN_CONTRACT.md)

The historical Android repositories and SableOS-native remain separate. Owner alone merges and installs. Apache-2.0.
