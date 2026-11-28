# Windows x64 build and installer smoke prototype

This is an opt-in prototype, not a release job or evidence that Windows installs work yet. It splits the build from the smoke test so the VM testing the installer has no build toolchain or Conan cache. It makes no changes to the other platforms' build scripts.

## Build on Windows

Use a native x64 Windows machine (or a Windows Actions runner) with Git, CMake 3.23+, Conan 2, Visual Studio 2022 with Desktop development with C++ and a Windows SDK, and NSIS 3. Open x64 PowerShell. In a clean CI environment run `conan profile detect` once; on a workstation use a Conan default profile that detects the installed VS 2022 compiler. From the repo root:

```powershell
.\packaging\windows-prototype\build-installer.ps1 -Snapshot
```

To build a release candidate, check out the intended tag in a separate clean checkout containing these scripts, then pass `-Tag` with that tag name instead of `-Snapshot`. The script verifies the tag resolves to the current commit and rejects uncommitted changes in tag mode. It does not create, move, or publish tags. Pass `-MakeNsis` if NSIS is installed outside its usual Program Files (x86) location.

The script initializes pinned Hazel, builds Release x64 with CMake and Conan, runs CTest, and packages the CMake install tree. It writes an unsigned `Speedball-<label>-windows-x64.exe` and `.sha256` file to `dist/<label>/`. Snapshot labels include the base commit, not a fingerprint of uncommitted changes. The installer targets `Program Files\Speedball`, adds a Start menu shortcut and registers an uninstaller. Upgrade and signing are not part of this prototype.

## Test on a clean Windows guest

Use a trusted **x86_64 Linux** Docker host with Docker Compose v2, functional `/dev/kvm` and `/dev/net/tun`, and enough capacity for a 4-vCPU, 6 GiB RAM, 64 GiB virtual disk guest. The container downloads Windows installation media on a cold run, which can mean several GB per job. Have appropriate Windows licensing for the guest. Docker Desktop on macOS cannot run this KVM test.

Transfer the generated installer to the Linux host (verify its SHA-256 sidecar if transferred separately). Run:

```sh
bash packaging/windows-prototype/run-smoke.sh /path/to/Speedball-setup.exe 11
```

Use `10` for a separate Windows 10 run. The script accepts only a trusted Speedball installer: the guest runs it as administrator. Each invocation gets its own Compose project and disposable VM disk. No ports are published, and the container only mounts a scratch OEM input and result folder, not the repository. Dockur runs `oem/install.bat` during unattended setup. The guest checks silent installation, AMD64 executable format, the Start menu shortcut and uninstall registration, runs `--check-assets` from a different directory, then uninstalls and checks cleanup. This does not exercise the GUI, real audio output, or controllers.

The launcher exits nonzero on failure, early container exit, or timeout (`SPEEDBALL_SMOKE_TIMEOUT`, default 2700 seconds). See the printed `build/windows-smoke.*` directory for `docker.log` and, if the guest could publish through Dockur's `\\host.lan\Data` share, `results/speedball-smoke.log`. A timeout without a guest log may be Windows setup or the guest share rather than Speedball. The launcher tears down its Compose project and disk volume at exit.

## GitHub Actions handoff

No workflow is enabled yet. After a successful run on a known-good Linux KVM host, review [`github-actions.example.yml`](github-actions.example.yml) and copy it to `.github/workflows/`. It is manually dispatched and uses the `speedball-kvm` runner label. The two jobs are:

1. On a Windows x64 runner with VS 2022, check out the release tag, install Conan 2 and NSIS, run the build command in tag mode, and upload the installer and checksum as a job artifact.
2. On a dedicated, preferably ephemeral self-hosted x86_64 Linux runner with KVM, download that exact artifact and run the smoke launcher. Use `10` and `11` as a matrix once both have been verified. Upload `build/windows-smoke.*/docker.log` and `build/windows-smoke.*/results/` even on failures; give the job more time than the launcher timeout plus cleanup.
3. Do not schedule untrusted PR jobs on the KVM runner. Do not assume the chosen GitHub-hosted runner exposes `/dev/kvm`; verify it before switching away from a dedicated host.

Upstream reference: [`dockur/windows` v6.06](https://github.com/dockur/windows/tree/v6.06).
