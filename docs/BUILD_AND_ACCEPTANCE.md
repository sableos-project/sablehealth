# Build, test and acceptance

Ubuntu 24.04 host (Qt 6.4+); install packages named in .github/workflows/quality.yml. Use the pinned Rust toolchain from repository root. The app itself has no third-party Rust dependencies. Build and test in a fresh working copy; no physical-device commands.

```sh
git status -sb
git rev-parse HEAD
bash tools/preflight.sh
./build/sablehealth
```

Expected successful native preflight: PASS_SH_N0_LOCAL_NATIVE_TESTS_NOT_PHYSICAL_ACCEPTANCE. CTest includes adapter tests and software-rendered QML smoke at three logical viewport sizes, cycling through all seven pages. It is not screenshot comparison, physical touch/keyboard qualification, performance qualification, or proof of shell integration. For clean coverage use the CI commands, GCC/GCOV and cargo-llvm-cov; require genuine reports and >=80% line coverage in each language module independent of Sonar new-code gate. Qt lint required, no blanket suppression. Security commands in same workflow; run full redacted history scan before publishing. On first PR, Sonar may need a main baseline and CI-based analysis (disable automatic analysis only in the owner-configured project if required by Sonar); don't skip its gate or use fake coverage. API token is repository SONAR_TOKEN, never print its value.

SH-N0 R2 correction: hosted run 52027904204 at 686c72fae96a passed Rust formatting, Clippy, three Rust tests, native compilation, QML lint, adapter test and dependency/license/secret review; all three GUI smoke tests failed on the same Qt Quick Layouts polish loop. The scroll viewport now determines content width, and the positioners determine content height without a filling layout inside implicit-height tiles. The warning-failure rule and every existing viewport test are retained. The corrected exact head still requires hosted native, coverage, Sonar and security results before merge.

SH-N0 R3 configuration correction: the owner confirmed the existing repository Actions secret is SONAR_TOKEN. Run 52028977480 (both attempts at 48dc70a29992) passed native preflight, Rust/C++ coverage and security checks but failed the missing-token guard before Sonar analysis because the workflow looked up a different name. Both workflow references now use the existing secret name, and the presence check precedes dependency installation for trusted runs. No secret value was inspected, changed or logged, and the quality gate remains required. Exact-head hosted checks still required before merge.

SH-N0 R4 quality correction: Sonar run 52030299858 (47ab2a6eb79a) uploaded analysis and failed independent checks at 68.2% new-code coverage, 14.35% duplication (100 Rust catalog lines) and C security rating (githubactions:S8545, Go dependency lock). The refactored widget constructors retain ordered IDs, names, demo values, details and graph flags. New contract tests cover real check_contract.py and isolated malformed inputs; Python coverage is measured with coverage.py and imported by Sonar. Native tests now exercise eight invalid viewport sizes, default smoke, help/version and adapter rejection/signals in addition to the original three viewport tests. Raw GCOV line and branch coverage is retained and printed, with the original 80% line gate. Sonar's C++ XML uses gcovr's documented exception-only branch filter to omit compiler-generated unwind arcs; no production files or source decisions are excluded, and a second 80% line gate applies. Gitleaks v8.24.3 is built at exact upstream commit 107a41827bb6698dbbff756b2300537774a1d84c, using its go.mod/go.sum with readonly resolution, public checksum validation, and an unchanged-lock check. No Sonar threshold, issue suppression or file exclusions are changed. Exact-head hosted qualification and physical-device acceptance remain distinct.

Manual review: default no-data, Demo explicit, swap selected slots, reject duplicate selection, Cancel not committing, Restore defaults then Save, switch theme, all five tabs and Sources/Settings. Resize square and tall. Demo does not persist, history disappears after switching No records, no account prompts and no live values. Check focus and touch targets. No ADB, device root, image flash, or destructive operations. On owner hardware test later through agreed native app packaging rather than Android tooling. Record exact commit and tool versions.

Rollback: discard the standalone build and leave draft unmerged. No production data, extra permissions, installed OS app or sibling repository changes. Never reset or overwrite owner work.

SH-N1 0.2.0 is a draft implementation; current scope and incomplete acceptance are in SH_N1.md. Native preflight result uses PASS_SH_N1_LOCAL_NATIVE_TESTS_NOT_PHYSICAL_ACCEPTANCE.
