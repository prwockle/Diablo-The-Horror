# Builds Diablo: The Horror into build\ (GameFolder in personal.props).
# Unlike build.ps1 this picks the toolset that matches the installed Visual Studio:
#   VS 2019 -> v142, VS 2022 -> v143, VS 2026 -> v145.
# usage: .\build-horror.ps1 [Release|Debug]
param([string]$Config = 'Release', [string]$GameFolder = '')
# -GameFolder .\build_next builds the exe somewhere else (give the full path), e.g. while a game window is
# still holding build\DH.exe open (the linker cannot overwrite a running exe).

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) { throw 'vswhere.exe not found (no Visual Studio installed).' }
$vs = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -format json | ConvertFrom-Json | Select-Object -First 1
if (-not $vs) { throw 'No Visual Studio with MSBuild found.' }

$major = [int]$vs.installationVersion.Split('.')[0]
$toolset = switch ($major) { 16 { 'v142' } 17 { 'v143' } default { 'v145' } }
$msbuild = Join-Path $vs.installationPath 'MSBuild\Current\Bin\MSBuild.exe'

Write-Host "Using $($vs.displayName) $($vs.installationVersion), toolset $toolset"
Set-Location $PSScriptRoot
$extra = @()
if ($GameFolder) {
    # forward slashes: a trailing backslash would swallow the closing quote of the argument
    $extra += ('/p:GameFolder=' + $GameFolder.TrimEnd('\', '/').Replace('\', '/') + '/')
    New-Item -ItemType Directory -Force -Path $GameFolder | Out-Null
    Write-Host "Output folder: $GameFolder"
}
& $msbuild TheHorror.sln "/p:Configuration=$Config" /p:Platform=Win32 "/p:PlatformToolset=$toolset" /m /nologo /v:minimal @extra
exit $LASTEXITCODE
