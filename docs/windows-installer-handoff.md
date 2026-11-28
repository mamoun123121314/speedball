# Windows x64 installer: build and acceptance spec

**Deliverable:** From a fresh clone, build the Release game, pass CTest, create an unsigned NSIS installer and checksum, and prove that **that exact installer** can install, play, and uninstall on clean Windows. Report build, install, gameplay, and uninstall separately. A green CTest run is not a Windows installer verdict.

## 1. Prepare the build host

Use native **64-bit PowerShell on Windows x64**, preferably Developer PowerShell for VS 2022. Install Git, Visual Studio 2022 (or Build Tools) with **Desktop development with C++**, the x64 MSVC v143 tools and a Windows SDK, CMake 3.23+ with CTest, Conan 2, and NSIS 3. Allow network access for Hazel and Conan dependencies. Use a short checkout path, e.g. `C:\src\speedball`.

From the root of the clone:

```powershell
git status --short --branch
git rev-parse HEAD
git submodule update --init extern/Hazel
git submodule status extern/Hazel
cmake --version
ctest --version
conan --version
conan profile list
```

Record the commit. Use a clean checkout so the artifact is reproducible; initialize only the pinned Hazel checkout, not its nested submodules. If Conan has no default profile, run `conan profile detect` once in the VS environment. Check `conan profile show` for the expected MSVC compiler and x86_64 architecture. The repo's `dev` preset and `build_and_run.sh` are Unix paths, not the Windows build procedure.

## 2. Build, test, and package

Run the checked-in [build driver](../packaging/windows-prototype/build-installer.ps1) from the repo root. It chooses VS 2022 x64, a static Release CRT, and a fresh `build/windows-x64/` directory. In order, it installs Conan dependencies, configures with tests enabled, builds Release, runs `ctest -C Release`, stages the CMake install tree, then runs NSIS on **`stage/bin`**. Package the staged tree, not the VS `Release` directory: the latter is not a complete game installation.

```powershell
.\packaging\windows-prototype\build-installer.ps1 -Snapshot
```

If NSIS isn't in its default location, supply `-MakeNsis` with the full path to `makensis.exe`. For an explicitly requested tagged build, check out the exact tag in a clean clone and use `-Tag <tag>` **instead of** `-Snapshot`. For this handoff use `-Snapshot` to test the current code; there is no need to create a release tag.

**Gate:** All discovered CTest cases pass, including `Assets.InstalledFromOtherCwd`, and the driver prints `Installer:`. Verify the two artifacts rather than taking an older `.exe` from a previous run:

```powershell
$sha = (git rev-parse HEAD).Trim()
$label = 'snapshot-' + $sha.Substring(0,12)  # For a tagged build use the exact tag.
$exe = (Resolve-Path "dist\$label\Speedball-$label-windows-x64.exe").Path
$expected = ((Get-Content -LiteralPath "$exe.sha256" -Raw).Trim() -split '\s+')[0]
if ((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $expected) { throw 'Installer hash mismatch' }
```

Keep the `.exe`, its `.sha256`, the tool versions, and the build/test output together. On failure, stop at the first failing stage and preserve its build directory and exit/error output. For a CTest failure, rerun `ctest --test-dir <that-build-directory> -C Release --rerun-failed --output-on-failure`. Do not skip failing tests to produce the installer.

## 3. Test the delivered installer, not the build machine

Use a disposable Windows 10 or 11 **x64** VM or separate clean machine. Record the OS version; claim only versions actually tested. Use a graphical session with accelerated graphics for gameplay. No repo checkout, Conan cache, or developer tools should be needed. Start with no prior Speedball install. Transfer **only the installer and checksum**, recompute the hash there, and compare with the build-host hash before approving elevation.

1. **Install:** Run the installer and approve UAC. The [NSIS definition](../packaging/windows-prototype/speedball.nsi) installs machine-wide. Verify `%ProgramFiles%\Speedball\bin\speedball.exe`, a Speedball entry in Installed Apps, and the all-users Start menu shortcut pointing to the installed executable.
2. **Check deployed assets:** In native x64 PowerShell, run the following from outside the install directory. Require exit code zero; a missing DLL, missing sprite, title, or audio file is a failure. Do not add development directories to `PATH` to make the test pass.

   ```powershell
   $root = Join-Path $env:ProgramFiles 'Speedball'
   $game = Join-Path $root 'bin\speedball.exe'
   $p = Start-Process -FilePath $game -ArgumentList '--check-assets' -WorkingDirectory $env:TEMP -Wait -PassThru
   if ($p.ExitCode -ne 0) { throw "Installed asset check failed: $($p.ExitCode)" }
   ```

3. **Play:** Launch from the Start menu as a normal user. Verify the animated title and audio (and toggle fullscreen and back if the tested revision offers it), then play a 1v1 through character selection, map voting, and kickoff. Verify movement, a goal, and pause/resume. With two controllers available, identify both in Controller Settings and verify each moves only its own player. If audio, GPU, or controllers are unavailable in the guest, record the limitation and run the missing checks on suitable hardware rather than marking them passed.
4. **Uninstall:** Close the game. With administrator permission, add a uniquely named text file containing a known message beside `speedball.exe`. Uninstall using Installed Apps. Verify that the text file and its contents survive, and that the install root contains only `bin` and that file. Remove the test file and its now-empty directories manually. Verify that the all-users shortcut (`[Environment]::GetFolderPath('CommonPrograms')` plus `Speedball.lnk`), and 64-bit `HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\Speedball` entry are gone. Restore the VM snapshot before repeating for another build.

**Optional automated clean-guest gate:** With an x86_64 **Linux KVM** host, follow [the existing smoke procedure](../packaging/windows-prototype/README.md#test-on-a-clean-windows-guest) for the same installer. It checks silent install, AMD64 payload, shortcut/registry, installed assets, and uninstall. Its guest script publishes to Dockur's `\\host.lan\Data` share; use the manual steps above on an ordinary Windows VM. Automated smoke does not replace GUI, audio, or physical-controller checks.

## 4. Handoff evidence

Clean-machine gameplay is **pending** until a tester completes the steps above with the **rebuilt** installer. A result from the earlier beta artifact does not qualify a new binary. For an Actions candidate, compare `Get-FileHash -Algorithm SHA256` of the extracted `.exe` against its entry in `SHA256SUMS` (not the hash of the artifact ZIP).

Return the commit and build label, toolchain and Windows versions, artifact path/size/SHA-256, CTest pass/fail totals, and clean-host install / asset check / play / uninstall results. Include logs or exact repro steps for failures and explicitly list anything not tested. Keep installer binaries and guest logs outside the source commit. Signing, upgrades and publishing a release are separate work.
