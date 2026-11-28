# Build, test, and release with GitHub Actions

Pull requests and pushes to `main` run **CI**. Windows x64, Apple Silicon macOS, Ubuntu 24.04 amd64, Debian 12 arm64, and Rocky Linux 9 x86_64 each compile the game, run CTest, build the installer, and smoke-test the installed payload. CTest uses virtual controllers. The Windows hosted smoke is not Windows 10/11 clean-VM or gameplay qualification; see the [Windows handoff](windows-installer-handoff.md) for those checks. The Linux smoke does not validate graphical performance or real devices.

## Build candidates without publishing

After the workflows are on `main`, open **Actions → Release installers → Run workflow**, select `main`, enter a version such as `v0.1.0-beta.1`, and leave **publish** unchecked. On success, download the five stage artifacts and `SHA256SUMS` from the run. This does not create a tag or a GitHub Release. For local candidates, initialize `extern/Hazel` and use the appropriate driver:

```sh
# Apple Silicon, with Xcode/Command Line Tools, Conan 2 and Python 3.12
bash packaging/macos/build-and-test.sh v0.1.0-beta.1 dist/macos-arm64
# Linux with Docker; replace ubuntu-amd64 with debian-arm64 or el9-x86_64 as needed
bash packaging/linux/build-and-test.sh ubuntu-amd64 v0.1.0-beta.1 dist/ubuntu-amd64
```

Use native x64 PowerShell with MSVC 2022, Conan, Python, CMake and NSIS for Windows:

```powershell
.\packaging\windows-prototype\build-installer.ps1 -ReleaseCandidate v0.1.0-beta.1 -OutputDirectory dist/windows-x64
```

## Publish

Dispatch the same workflow from `main` with **publish** checked and an unused `vMAJOR.MINOR.PATCH` or `vMAJOR.MINOR.PATCH-beta.N` value. It builds from the dispatch commit, verifies the complete installer set, uploads it to a draft, checks the uploaded digests, sets a tag at the tested commit, then publishes. Beta versions are marked prerelease. No GitHub personal token or extra repository secret is required; the publisher job uses GitHub’s built-in token. If repository or organization rules disallow tag creation by GitHub Actions, publication stops instead of bypassing the rule.

Download the installer for your architecture from the Release page, alongside `SHA256SUMS`. The six files are an NSIS `.exe`, macOS `.dmg` and `.pkg`, Ubuntu amd64 and Debian arm64 `.deb`s, and an EL9 x86_64 `.rpm`. The game and assets are included; Linux still uses distro system libraries and graphics/audio support (X11/XWayland and ALSA). macOS requires 15+ on Apple Silicon; installers are not Developer ID signed or notarized. No installer requires Conan, CMake or the source tree at runtime.

If a job fails, use **Actions → failed run → failed job** for the logs. Do not start a second release with the same version. For a transient publisher failure, rerun only the failed publisher job while the original artifacts are available. A matching draft resumes only if its existing files match the verified hashes; a different commit, changed artifact, or published release stops the run. If original artifacts have expired, inspect the draft manually and choose a new version rather than overwriting the old tag. Releases are not created by a PR, and this does not enable the optional `dockurr/windows` KVM workflow.
