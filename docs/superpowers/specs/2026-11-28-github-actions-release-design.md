# GitHub Actions build, test, and release

## Goal

Give Speedball contributors useful pull-request checks and give maintainers a repeatable way to publish a tested set of installers from one commit. Ship the game executable, required non-system runtimes, sprites, title art, soundtrack, and other runtime files. The approved soundtrack can be included in the public repository and releases. No game changes, online services, or binary installer files in Git history.

## Workflow choice

Use **separate CI and Release entry points** backed by one reusable build/test/package workflow. CI runs on pull requests and pushes to `main` with read-only repository permissions; it never tags or publishes. Release is manually dispatched from the default branch with a version such as `v0.1.0-beta.1`, and builds the exact dispatch commit. The publication job has write access only after all required stages succeed. Alternatively, a tag-push workflow would be smaller but require a maintainer to create the tag before testing and would not meet the requirement to create it in the pipeline. An automatic release on each merge adds a version-allocation policy and publishes even routine changes; do neither in the first pass.

## Required platform stages

| Stage | Build/test environment | Installer and checks |
| --- | --- | --- |
| Windows x64 | Native MSVC on a Windows hosted runner; use Conan/CMake and the existing NSIS prototype as the starting point | `.exe` for Windows 10/11 x64. Prefer a static MSVC CRT; stage any remaining non-system DLLs beside the executable. Verify AMD64 payload, silent installation, installed `--check-assets` from another directory, shortcut/registration, and uninstall on hosted Windows. Keep the separate `dockurr/windows` test opt-in until a trusted x86_64 Linux KVM host exists; hosted smoke is not Windows 10/11 clean-VM qualification. |
| macOS Apple Silicon | Native ARM64 macOS runner, Apple toolchain, deployment target macOS 15 | `.dmg` with `Speedball.app` and Applications shortcut; `.pkg` installing in `/Applications`. Verify the app has the expected architecture/minimum OS and no developer-path dylib dependencies; run `--check-assets` against the packaged app. Ad hoc app signing if needed for execution; no Developer ID signing or notarization in this pass. |
| Ubuntu apt | Ubuntu 24.04 x64 build/runtime baseline | `amd64 .deb`. Verify package metadata, install with `apt` in a fresh target container, check assets and launcher, then uninstall. |
| Debian/Raspberry Pi apt | Debian 12 ARM64 build/runtime baseline on a hosted ARM64 runner | `arm64 .deb` for Debian 12 and proposed compatibility with Raspberry Pi OS Bookworm 64-bit. Run the same fresh-container smoke; hardware performance and compatibility still require Pi testing. |
| Enterprise Linux dnf | Rocky Linux 9 x86_64 build and runtime containers | `x86_64 .rpm` for the tested EL9 baseline. Fresh `dnf` install, asset/launcher check, and uninstall without relying on EPEL for a game-specific runtime. |

Run the full existing CTest suite in every stage with the available headless/dummy adapters and only virtual controllers where appropriate. Initialize the pinned Hazel submodule. Package the CMake install tree rather than copying the build tree. On Linux, keep `/usr/bin/speedball` and desktop files/icons in standard locations, assets under `/usr/share/speedball`, and private libraries (if needed) in a game-owned directory resolved relative to the executable. Statically link or privately bundle non-system libraries and preserve dependency notices. The OS still supplies standard system libraries and graphics/audio drivers; “self-contained” does not mean portable across unrelated OS versions or architectures. Verify imports from a clean runtime environment and reject build-host library paths.

## Release safeguards and artifacts

- Accept only explicit `vMAJOR.MINOR.PATCH` or `vMAJOR.MINOR.PATCH-beta.N` versions. Preserve the exact tag in artifact names, translate it for OS package metadata, and never move or overwrite an existing tag or release. Guard publishing to an explicitly dispatched default-branch commit and run at most one release at a time.
- CI exercises packaging and smoke checks without publishing or retaining the full payload by default. Release uses the same jobs with installer artifacts uploaded. Verify every expected filename, platform, architecture, bundle version, and source SHA. Publish SHA-256 checksums and supported-platform notes with the installers.
- After all jobs pass, use the built-in `GITHUB_TOKEN` with publisher-only `contents: write` to create a draft release and its tag targeting that exact commit. Upload and verify the complete set before publishing, and mark beta versions as prereleases. If publishing is interrupted, leave the draft unpublished; only resume it when it has the same source SHA and verified payload. For PRs keep permissions read-only and never run untrusted code on the optional KVM runner.
- Use the authenticated GitHub CLI to open a PR from `ci/build-and-release` to `main` after the initial baseline push succeeds. Monitor the actual PR checks and adjust based on logs. Validate the release path by building/checking artifacts without publishing on the PR; do not dispatch a real public release without a requested version. Document signing limits, local commands, and recovery from a failed run in the README. No new API key is expected; signing credentials are a separate future decision.
