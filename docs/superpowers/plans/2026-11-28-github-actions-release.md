# GitHub Actions Build and Release Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build, run all tests, and smoke-test installers in CI; publish a complete tested installer set as a versioned GitHub Release on request.

**Architecture:** PR CI and manual Release call the same five-stage build/test/package workflow using the same immutable source SHA. Packaging consumes the CMake install tree and verifies the resulting installers. Only a separate release publisher has repository write access.

**Tech Stack:** GitHub Actions and GitHub CLI, C++23, CMake/CTest, Conan 2, Python 3 standard library, Docker, NSIS and Apple packaging tools.

**Spec:** `docs/superpowers/specs/2026-11-28-github-actions-release-design.md`

## Global Constraints

- Required stages: Windows 10/11 x64 target (hosted Windows build), macOS 15 ARM64, Ubuntu 24.04 amd64, Debian 12 arm64, Rocky Linux 9 x86_64.
- Initialize only pinned `extern/Hazel`. Run the entire CTest suite with `--no-tests=error`; do not use skipped platform stages to satisfy the release gate.
- Ship executable, assets, and non-system runtimes with standard OS install paths. Never introduce a system requirement for EPEL or a developer tool. Package tests must run from a different working directory.
- PRs have read-only permissions and do not create tags, releases, or access a KVM runner. No PAT, signing, notarization, or automatic release on merge.
- Do not publish a real release during the PR. Push to `git@github.com:rarnold97/speedball.git`, not the old `origin` URL.

## Review Focus

- Leading zero or shell syntax in the release version: reject before work begins (Task 1).
- Reused filename, wrong source SHA, missing platform or corrupt artifact: block before a tag or Release is created (Tasks 1, 5).
- Installed executable depends on a build-only path or unbundled dependency: fail package smoke (Tasks 2, 3).
- RC build must not require creating the release tag first (Tasks 2, 4).
- Duplicate versions, publish retries, and untrusted PRs cannot overwrite a release (Task 5).

---

### Task 1: Validate versions and artifact provenance

**Files:** New `packaging/release_assets.py`, `tests/test_release_assets.py`.

**Interfaces:** `parse_version(str) -> ReleaseVersion` with `tag`, `numeric`, `debian`, `rpm_version`, `rpm_release`, `prerelease`; `asset_names(tag) -> tuple[str, ...]`; CLI `manifest --version VERSION --sha SHA --stage STAGE --directory PATH` and `verify --version VERSION --sha SHA --directory PATH`. Each uploaded stage includes a manifest listing its filenames, byte sizes, and SHA-256. Verify only the exact set and emit `SHA256SUMS`.

- [ ] Run `python3 -m unittest discover -s tests -p test_release_assets.py` against tests for `v1.2.3`, `v1.2.3-beta.4`, rejection of `beta.1`/`v01.2.3`/`v1.2.3;...`, and verification failure for missing, extra, stale-SHA, duplicate, or altered assets. Observe failure before implementing the module.
- [ ] Use RPM releases `1` and `0.beta.N`, Debian versions `1.2.3` and `1.2.3~beta.N`, and numeric `1.2.3` for Apple/Windows version fields. Filenames use prefix `Speedball-<tag>-` and suffixes `windows-x64.exe`, `macos-arm64.dmg`, `macos-arm64.pkg`, `ubuntu24.04-amd64.deb`, `debian12-arm64.deb`, `el9-x86_64.rpm`. Stream hashes; refuse symlinks/unexpected filenames and mixed provenance. Rerun unit tests; expect all pass.

### Task 2: Native Windows and macOS stages

**Files:** `packaging/windows-prototype/{build-installer.ps1,speedball.nsi,oem/smoke-installer.ps1}`, new `packaging/macos/build-and-test.sh`, `tests/installed_assets.cmake`, `CMakeLists.txt` if install metadata needs integration.

**Interfaces:** Write installers matching Task 1 into an explicit output directory supplied by the caller. Windows PowerShell supports `-ReleaseCandidate <version>` (no tag needed), while retaining `-Snapshot` and `-Tag`. macOS shell takes explicit version and output directory.

- [ ] Check a candidate builds without an existing tag; verify missing files from the CMake stage fail packaging. Continue to run Windows CTest with VS 2022 x64 Release, static CRT and the pinned Conan dependencies. Refactor the existing Windows smoke script so its checked operations can run on hosted Windows without Dockur's result share; preserve the opt-in Dockur guest wrapper. Assert expected PE machine, registry/shortcut before and after, and clean-path asset check. Inspect imports for non-system DLLs and verify staged ones are included.
- [ ] Build macOS arm64 with `CMAKE_OSX_DEPLOYMENT_TARGET=15.0`; run CTest, stage CMake install, set bundle version, verify runtime imports with `otool`, then use `pkgbuild` and `hdiutil`. Mount the image read-only, check packaged app architecture and assets, inspect `.pkg` payload, and detach on exit. Run on local Apple Silicon where practical; defer real Windows validation to the Windows Actions stage, not the Mac shell.

### Task 3: Linux package and clean install tests

**Files:** New `packaging/linux/{Dockerfile,build-and-test.sh,smoke-install.sh}`, `CMakeLists.txt` only for shared install changes, `tests/installed_assets.cmake` if the default local install layout changes.

**Interfaces:** `build-and-test.sh <ubuntu-amd64|debian-arm64|el9-x86_64> <version> <output-dir>` called with a read-only checkout, writable dedicated output, and Docker. Compile natively on matching-architecture runners. Use Ubuntu 24.04, Debian 12, and Rocky Linux 9 images for builds and matching clean smoke containers.

- [ ] Write the smoke driver first: reject wrong package architecture; require the package manager to install the exact file, executable/desktop entry to exist, `speedball --check-assets` to return zero from `/tmp`, and uninstall to remove executable and desktop entry. Check runtime imports from the installed executable. Run once against a missing/incorrect fixture and observe rejection.
- [ ] Build C++23 Release with tests and the pinned Conan deps, using Rocky's newer GCC toolset as needed. Choose static game libraries, leaving only documented distro system/driver dependencies; if an unavoidable game library is shared, stage it privately with a relative runtime search path. Use `/usr/share/speedball` for asset payload, generating launcher/adjacent asset paths from the staged install tree. Build the `.deb` and `.rpm` with Task 1 metadata. Run fresh-container smoke on all three matching targets; expect package metadata, asset and uninstall gates to pass. Validate that Rocky runtime can install without enabling EPEL.

### Task 4: Wire CI to reusable platform stages

**Files:** New `.github/workflows/{ci,platform-build}.yml`; `README.md` test instructions.

**Interfaces:** `platform-build.yml` exposes `workflow_call` inputs `source_sha`, `version`, `upload_installers`; CI passes the PR/push commit and a non-publishing candidate version such as `v0.0.0-beta.0`. Identify stages by the same names used in the manifest.

- [ ] Add Linux amd64, Linux ARM64, Windows x64 and macOS ARM64 labels to a five-stage matrix; verify `uname`/native architecture before building. Checkout exact SHA with credentials disabled and initialize only pinned Hazel. Run unit/installer checks via Tasks 1–3; enable uploads only for explicit release runs, retaining failure logs separately. CI uses `pull_request` and push to `main`, not `pull_request_target`. A failed job must remain failed.
- [ ] Run `actionlint .github/workflows/*.yml` and shell lints; expect no errors. Push branch to the explicitly requested remote after `main` lands and open a PR to `main`; `gh pr checks --watch --fail-fast` and `gh run view --log-failed` provide real runner evidence. Fix verified failures and rerun; do not claim a green CI until observed.

### Task 5: Gate Release publication

**Files:** New `.github/workflows/release.yml`; `packaging/release_assets.py`, `tests/test_release_assets.py`, `README.md`.

- [ ] Add failure cases for unsafe versions, non-default-branch dispatch, existing published tag/Release, and a draft for a different commit. Ensure a dry run cannot invoke any tag/release mutation. Run the unit tests and workflow lint before wiring write permission.
- [ ] Validate inputs before build. Use `workflow_dispatch`, default-branch gating, `cancel-in-progress: false` concurrency, exact SHA passed to the reusable workflow and read-only packagers. Publisher needs all required stages, gets `contents: write`, downloads and verifies manifests/checksums, then creates a draft at the exact SHA, attaches files, ensures the tag points to that SHA, and publishes only the complete set. Refuse confusing duplicate versions; resume an interrupted draft only after verifying matching source and payload. Keep test publications disabled unless a version is separately requested.
- [ ] Document supported targets, manual dispatch, artifact checks, unsigned installer caveats, and recovery. Watch the PR CI and report URLs, checks and any target or publication path not run. Do not merge the PR without a request.
