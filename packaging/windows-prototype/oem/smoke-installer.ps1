# Prototype: this installs and removes Speedball machine-wide. Run only in a disposable Windows guest.
param(
    [Parameter(Mandatory)][string]$Installer,
    [string]$ResultsDirectory,
    [string]$ExpectedVersion
)
$ErrorActionPreference = 'Stop'
$guest = -not $ResultsDirectory
$results = if ($guest) { '\\host.lan\Data' } else { $ResultsDirectory }
if (-not $guest) { New-Item -ItemType Directory -Force -Path $results | Out-Null }
$log = Join-Path $env:TEMP 'speedball-smoke.log'
$stderr = Join-Path $env:TEMP 'speedball-assets.stderr.log'
$stdout = Join-Path $env:TEMP 'speedball-assets.stdout.log'
$verdict = 'FAIL'

function Assert-Amd64Executable([string]$Path) {
    $reader = New-Object IO.BinaryReader ([IO.File]::OpenRead($Path))
    try {
        if ($reader.ReadUInt16() -ne 0x5a4d) { throw "Not an MZ executable: $Path" }
        $reader.BaseStream.Position = 0x3c
        $reader.BaseStream.Position = $reader.ReadUInt32()
        if ($reader.ReadUInt32() -ne 0x4550 -or $reader.ReadUInt16() -ne 0x8664) {
            throw "Not a Windows AMD64 executable: $Path"
        }
    } finally { $reader.Dispose() }
}

Start-Transcript -Path $log -Force | Out-Null
try {
    if ($env:PROCESSOR_ARCHITECTURE -ne 'AMD64') { throw 'Expected native x64 Windows.' }
    Write-Host (Get-CimInstance Win32_OperatingSystem | Select-Object Caption, Version, OSArchitecture | Out-String)
    Write-Host "Installer SHA-256: $((Get-FileHash -LiteralPath $Installer).Hash)"
    $root = Join-Path $env:ProgramFiles 'Speedball'
    $game = Join-Path $root 'bin\speedball.exe'
    $uninstaller = Join-Path $root 'Uninstall.exe'
    $shortcut = Join-Path ([Environment]::GetFolderPath('CommonPrograms')) 'Speedball.lnk'
    $registry = 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\Speedball'
    if ((Test-Path $root) -or (Test-Path $shortcut) -or (Test-Path $registry)) {
        throw 'This is not a clean Speedball installation target.'
    }

    Write-Host 'Installing silently into Program Files.'
    $process = Start-Process -FilePath $Installer -ArgumentList '/S' -Wait -PassThru
    if ($process.ExitCode -ne 0) { throw "Installer exited with $($process.ExitCode)." }
    Assert-Amd64Executable $game
    $record = Get-ItemProperty -LiteralPath $registry
    if ($record.InstallLocation -ne $root -or ($ExpectedVersion -and $record.DisplayVersion -ne $ExpectedVersion)) {
        throw 'Missing or incorrect Add/Remove Programs record.'
    }
    if (-not (Test-Path -LiteralPath $shortcut -PathType Leaf)) { throw 'Missing Start menu shortcut.' }
    $shell = New-Object -ComObject WScript.Shell
    if ($shell.CreateShortcut($shortcut).TargetPath -ne $game) { throw 'Incorrect Start menu shortcut target.' }

    Write-Host 'Checking installed assets from a different working directory.'
    $process = Start-Process -FilePath $game -ArgumentList '--check-assets' -WorkingDirectory $env:TEMP `
        -RedirectStandardError $stderr -RedirectStandardOutput $stdout -Wait -PassThru
    Get-Content -LiteralPath $stdout, $stderr | Write-Host
    if ($process.ExitCode -ne 0) { throw "Installed asset check exited with $($process.ExitCode)." }

    $bin = Split-Path -Parent $game
    $foreign = Join-Path $bin ('player-note-' + [guid]::NewGuid() + '.txt')
    [IO.File]::WriteAllText($foreign, 'Keep this player file.')
    $foreignHash = (Get-FileHash -LiteralPath $foreign).Hash
    Write-Host 'Uninstalling and checking that only the unrelated file survives.'
    $process = Start-Process -FilePath $uninstaller -ArgumentList '/S' -WorkingDirectory $env:TEMP -Wait -PassThru
    if ($process.ExitCode -ne 0) { throw "Uninstaller exited with $($process.ExitCode)." }
    $remaining = @(Get-ChildItem -LiteralPath $root -Force -Recurse)
    if ($remaining.Count -ne 2 -or ($remaining.FullName -notcontains $bin) -or
        ($remaining.FullName -notcontains $foreign) -or (Get-FileHash -LiteralPath $foreign).Hash -ne $foreignHash) {
        throw 'Uninstall removed or changed the unrelated file, or left packaged content behind.'
    }
    if ((Test-Path $shortcut) -or (Test-Path $registry)) { throw 'Uninstall left launcher or registry metadata.' }
    Remove-Item -LiteralPath $foreign
    [IO.Directory]::Delete($bin)
    [IO.Directory]::Delete($root)
    $verdict = 'PASS'
    Write-Host 'PASS: install, installed asset check, and uninstall.'
} catch {
    Write-Host "FAIL: $_"
} finally {
    Stop-Transcript | Out-Null
}

# Publish the verdict last so the host never sees a partially written result.
for ($i = 0; $i -lt $(if ($guest) { 30 } else { 1 }); $i++) {
    try {
        Copy-Item -LiteralPath $log -Destination $results -Force
        Set-Content -LiteralPath (Join-Path $results 'result.tmp') -Value $verdict -Encoding Ascii
        Move-Item -LiteralPath (Join-Path $results 'result.tmp') -Destination (Join-Path $results 'result.txt')
        if ($verdict -eq 'PASS') { exit 0 }
        exit 1
    } catch {
        if ($guest) { Start-Sleep -Seconds 5 }
    }
}
throw "Cannot publish smoke result to $results. Guest log: $log"
