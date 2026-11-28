# Prototype: run on Windows x64 with Visual Studio 2022, Conan 2, CMake and NSIS.
[CmdletBinding(DefaultParameterSetName = 'Snapshot')]
param(
    [Parameter(Mandatory, ParameterSetName = 'Snapshot')][switch]$Snapshot,
    [Parameter(Mandatory, ParameterSetName = 'Tag')]
    [ValidatePattern('^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$')][string]$Tag,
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
    if ($Tag) {
        $tagCommit = Invoke-Checked git @('rev-parse', '--verify', "refs/tags/$Tag^{commit}")
        if ($commit -ne $tagCommit -or (Invoke-Checked git @('status', '--porcelain'))) {
            throw "Check out tag $Tag in a clean checkout before building its installer. Use -Snapshot for local changes."
        }
        $label = $Tag
    } else {
        $label = "snapshot-$($commit.Substring(0, 12))"
    }

    if (-not (Test-Path -LiteralPath $MakeNsis -PathType Leaf)) { throw "NSIS not found: $MakeNsis" }
    $MakeNsis = (Resolve-Path -LiteralPath $MakeNsis).Path
    Invoke-Checked git @('submodule', 'update', '--init', 'extern/Hazel')

    $build = Join-Path $repo "build/windows-x64/$label-$([Guid]::NewGuid().ToString('N').Substring(0, 8))"
    $deps = Join-Path $build 'deps'
    $stage = Join-Path $build 'stage'
    $dist = Join-Path $repo "dist/$label"
    $generator = 'Visual Studio 17 2022'
    # Use VS and a static CRT so a clean test guest does not need the build machine's VC runtime.
    Invoke-Checked conan @('install', '.', '-of', $deps, '--build=missing', '-s:h', 'arch=x86_64',
        '-s:h', 'compiler=msvc', '-s:h', 'compiler.cppstd=23', '-s:h', 'compiler.runtime=static',
        '-s:h', 'compiler.runtime_type=Release', '-s:h', 'build_type=Release',
        '-c:h', "tools.cmake.cmaketoolchain:generator=$generator")
    Invoke-Checked cmake @('-S', '.', '-B', $build, '-G', $generator, '-A', 'x64',
        "-DCMAKE_TOOLCHAIN_FILE=$deps/conan_toolchain.cmake", '-DBUILD_TESTING=ON')
    Invoke-Checked cmake @('--build', $build, '--config', 'Release', '--parallel')
    Invoke-Checked ctest @('--test-dir', $build, '-C', 'Release', '--output-on-failure', '--no-tests=error')
    Invoke-Checked cmake @('--install', $build, '--config', 'Release', '--prefix', $stage)

    # NSIS resolves payload and output paths relative to the script directory.
    Copy-Item (Join-Path $PSScriptRoot 'speedball.nsi') -Destination $build
    Invoke-Checked $MakeNsis @('/WX', "/DBUILD_LABEL=$label", (Join-Path $build 'speedball.nsi'))
    $name = "Speedball-$label-windows-x64.exe"
    New-Item -ItemType Directory -Force -Path $dist | Out-Null
    $artifact = Join-Path $dist $name
    Copy-Item (Join-Path $build $name) -Destination $artifact -Force
    $hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $artifact).Hash.ToLowerInvariant()
    Set-Content -LiteralPath "$artifact.sha256" -Encoding Ascii -Value "$hash  $name"
    Write-Host "Installer: $artifact (HEAD $commit)"
} finally {
    Pop-Location
}
