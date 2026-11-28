# Local tagged Speedball installers

## Goal

Produce installable files from a local Git tag, using one documented workflow that can later be called from CI. Target Windows 10/11 x64, macOS Apple Silicon, Debian-family amd64 and arm64 (including 64-bit Raspberry Pi OS), and RHEL-family x86_64. Users install through their OS and launch from the normal application launcher without needing build tools. This pass does not publish packages, configure package repositories or CI, sign/notarize artifacts, or qualify game performance on new hardware.

## Approach

Use the existing CMake build and install rules as the source of the package payload. Run Linux builds in Docker Compose using a Debian-family image and a RHEL-family image appropriate to the tested release baselines. Cross-compile Windows under Linux with MinGW-w64 and produce an NSIS `.exe`. Build Apple Silicon natively with the macOS SDK and package with Apple installer tools. Prefer this split over trying to run macOS or Windows container images on Docker Desktop for Mac; those are not supported by its Linux daemon. A native Windows job is a fallback if the cross build cannot ship a self-contained runnable program, not something to silently substitute for a verified installer.

## Release inputs and outputs

- Accept an explicit existing tag. Resolve it to a commit and build its tracked files and pinned Hazel checkout in a separate staging tree; ignore working-tree changes. Missing tags and missing pinned sources fail clearly. Packaging tools may be invoked from the current checkout while the payload is staged from the tag. Any package-specific source changes required by the payload must be present in the tagged input.
- First local tag: `beta.1`. Map it to package-manager-safe prerelease version fields without losing the exact tag in the filename or provenance. Do not auto-create, move or push tags as part of a build.
- Bind mount a git-ignored `dist/` for the container artifacts; the native Mac build writes to the same `dist/<tag>/` directory. Use filenames with the original tag, OS and architecture. Record the source commit and SHA-256 of the finished files. Provide per-target invocation so one platform can be rebuilt or tested without building the others.
- Windows: Program Files → Speedball, with Start menu entry and uninstaller; ship any non-system runtime DLLs beside the executable. macOS: `/Applications/Speedball.app` via `.pkg`. Linux: executable in `/usr/bin`, resources in `/usr/share/speedball`, launcher and icons in the system desktop locations. Assets must resolve independent of the current working directory. Declare runtime dependencies or bundle compatible runtimes as appropriate for the native format; record actual minimum tested OS releases rather than promising compatibility across all derivatives.

## Acceptance checks

Build each artifact from the same commit. Inspect package version, architecture, executable and assets. Install each Linux package through `apt` or `dnf` in a clean container matching the stated baseline, then run `speedball --check-assets` from outside the install directory; check uninstall. Inspect the Mac package payload and smoke-test the staged app without requiring administrator changes to the build host. Check Windows PE architecture and runtime imports; a cross-build is not a substitute for a Windows install/run test. Document unsigned-package warnings and the user's remaining platform checks. Keep existing developer builds and the installed-assets test working.
