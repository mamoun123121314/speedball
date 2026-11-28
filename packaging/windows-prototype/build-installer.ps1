# Prototype: run on Windows x64 with Visual Studio 2022, Conan 2, CMake and NSIS.
[CmdletBinding(DefaultParameterSetName = 'Snapshot')]
param(
    [Parameter(Mandatory, ParameterSetName = 'Snapshot')][switch]$Snapshot,
    [Parameter(Mandatory, ParameterSetName = 'Tag')]
    [ValidatePattern('^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$')][string]$Tag,
    [Parameter(Mandatory, ParameterSetName = 'Candidate')][string]$ReleaseCandidate,
    [string]$OutputDirectory,
    [string]$MakeNsis = "${env:ProgramFiles(x86)}\NSIS\makensis.exe"
)
$ErrorActionPreference = 'Stop'

function Invoke-Checked {
    param([string]$Command, [string[]]$Arguments)
    & $Command @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Command exited with status $LASTEXITCODE" }
}

if ($env:OS -ne 'Windows_NT' -or $env:PROCESSOR_ARCHITECTURE -ne 'AMD64') {
    throw 'Run this script in a native x64 PowerShell session on Windows.'
}
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Push-Location $repo
try {
    $commit = Invoke-Checked git @('rev-parse', 'HEAD')
    $numeric = '0.0.0'
    if ($ReleaseCandidate) {
        $numeric = Invoke-Checked python @('packaging/release_assets.py', 'version', '--version', $ReleaseCandidate, '--field', 'numeric')
        if (Invoke-Checked git @('status', '--porcelain')) { throw 'Release candidates require a clean checkout.' }
        $label = $ReleaseCandidate
    } elseif ($Tag) {
        $tagCommit = Invoke-Checked git @('rev-parse', '--verify', "refs/tags/$Tag^{commit}")
        if ($commit -ne $tagCommit -or (Invoke-Checked git @('status', '--porcelain'))) {
            throw "Check out tag $Tag in a clean checkout before building its installer. Use -Snapshot for local changes."
        }
        $label = $Tag
        if ($Tag -match '^v[0-9]') {
            $numeric = Invoke-Checked python @('packaging/release_assets.py', 'version', '--version', $Tag, '--field', 'numeric')
        }
    } else {
        $label = "snapshot-$($commit.Substring(0, 12))"
    }

    if (-not (Test-Path -LiteralPath $MakeNsis -PathType Leaf)) { throw "NSIS not found: $MakeNsis" }
    $MakeNsis = (Resolve-Path -LiteralPath $MakeNsis).Path
    Invoke-Checked git @('submodule', 'update', '--init', 'extern/Hazel')

    $build = Join-Path $repo "build/windows-x64/$label-$([Guid]::NewGuid().ToString('N').Substring(0, 8))"
    $deps = Join-Path $build 'deps'
    $stage = Join-Path $build 'stage'
    $dist = if ($OutputDirectory) { [IO.Path]::GetFullPath($(if ([IO.Path]::IsPathRooted($OutputDirectory)) { $OutputDirectory } else { Join-Path $repo $OutputDirectory })) } else { Join-Path $repo "dist/$label" }
    $generator = 'Visual Studio 17 2022'
    # Use VS and a static CRT so a clean test guest does not need the build machine's VC runtime.
    New-Item -ItemType Directory -Force -Path $build | Out-Null
    $graph = Join-Path $build 'conan-graph.json'
    Invoke-Checked conan @('install', '.', '-of', $deps, '--build=missing', '-s:h', 'arch=x86_64',
        '-s:h', 'compiler=msvc', '-s:h', 'compiler.cppstd=23', '-s:h', 'compiler.runtime=static',
        '-s:h', 'compiler.runtime_type=Release', '-s:h', 'build_type=Release', '-o', 'sdl/*:sdl2main=False', '--format=json', '--out-file', $graph,
        '-c:h', "tools.cmake.cmaketoolchain:generator=$generator")
    Invoke-Checked cmake @('-S', '.', '-B', $build, '-G', $generator, '-A', 'x64',
        "-DCMAKE_TOOLCHAIN_FILE=$deps/conan_toolchain.cmake", '-DBUILD_TESTING=ON')
    Invoke-Checked cmake @('--build', $build, '--config', 'Release', '--parallel')
    Invoke-Checked ctest @('--test-dir', $build, '-C', 'Release', '--output-on-failure', '--no-tests=error')
    Invoke-Checked cmake @('--install', $build, '--config', 'Release', '--prefix', $stage)

    $bin = Join-Path $stage 'bin'
    $program = Join-Path $bin 'speedball.exe'
    if (-not (Test-Path -LiteralPath $program -PathType Leaf)) { throw 'Missing installed speedball.exe' }
    Invoke-Checked python @('packaging/dependency_notices.py', $graph, (Join-Path $bin 'licenses'))
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    $vs = Invoke-Checked $vswhere @('-latest', '-version', '[17.0,18.0)', '-products', '*', '-requires',
        'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath')
    if (-not $vs) { throw 'Visual Studio 2022 C++ tools not found.' }
    $tools = Get-ChildItem (Join-Path $vs 'VC/Tools/MSVC') -Directory |
        Sort-Object { [Version]$_.Name } -Descending | Select-Object -First 1
    $imports = Invoke-Checked (Join-Path $tools.FullName 'bin/Hostx64/x64/dumpbin.exe') @('/dependents', $program)
    $dlls = @($imports | ForEach-Object { if ($_ -match '^\s+([A-Za-z0-9_.-]+\.dll)\s*$') { $Matches[1] } })
    if (-not $dlls) { throw 'No dependency list was reported by dumpbin.' }
    foreach ($dll in $dlls) {
        if ($dll -match '^(vcruntime|msvcp|concrt)' -or
            ($dll -notmatch '^(api-ms-win-|ext-ms-win-)' -and -not (Test-Path (Join-Path "$env:WINDIR/System32" $dll)))) {
            throw "Unexpected runtime DLL dependency: $dll"
        }
    }

    # Compile the owned paths into the uninstaller; never enumerate the live install tree to delete it.
    $entries = @(Get-ChildItem -LiteralPath $bin -Recurse -Force)
    $instructions = foreach ($entry in ($entries | Sort-Object { $_.FullName.Length } -Descending)) {
        $relative = $entry.FullName.Substring($bin.Length + 1)
        if ($relative.Contains('${') -or $relative.Contains('$%')) { throw "Unsupported NSIS preprocessor expression in: $relative" }
        $literal = $relative.Replace('$', '$$')
        $command = if ($entry.PSIsContainer) { 'RMDir' } else { 'Delete' }
        '{0} "$INSTDIR\bin\{1}"' -f $command, $literal
    }
    [IO.File]::WriteAllLines((Join-Path $build 'owned-payload.nsh'), [string[]]$instructions, [Text.UTF8Encoding]::new($true))

    # NSIS resolves payload and output paths relative to the script directory.
    Copy-Item (Join-Path $PSScriptRoot 'speedball.nsi') -Destination $build
    Invoke-Checked $MakeNsis @('/WX', "/DBUILD_LABEL=$label", "/DNUMERIC_VERSION=$numeric.0", (Join-Path $build 'speedball.nsi'))
    $name = "Speedball-$label-windows-x64.exe"
    New-Item -ItemType Directory -Force -Path $dist | Out-Null
    $artifact = Join-Path $dist $name
    Copy-Item (Join-Path $build $name) -Destination $artifact -Force
    if (-not $OutputDirectory) {
        $hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $artifact).Hash.ToLowerInvariant()
        Set-Content -LiteralPath "$artifact.sha256" -Encoding Ascii -Value "$hash  $name"
    }
    Write-Host "Installer: $artifact (HEAD $commit)"
} finally {
    Pop-Location
}
