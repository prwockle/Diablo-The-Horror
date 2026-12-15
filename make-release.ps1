# Puts the release zip of Diablo: The Horror together: dist\DiabloTheHorror-<version>.zip
# Build first (.\build-horror.ps1). No game data goes in: DIABDAT.MPQ and DHdata.mor are the player's own.
#   .\make-release.ps1                          takes build\DH.exe
#   .\make-release.ps1 -Exe .\build_next\DH.exe
param([string]$Exe = 'build\DH.exe', [string]$Version = '1.0')
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
if (-not (Test-Path $Exe)) { throw "No $Exe. Build first: .\build-horror.ps1" }

$name  = "DiabloTheHorror-$Version"
$stage = Join-Path $PSScriptRoot "dist\$name"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force "$stage\tools", "$stage\ambient", "$stage\voiceover" | Out-Null

Copy-Item $Exe "$stage\DH.exe"
Copy-Item 'lib\SmackW32.DLL', 'lib\Strm2.dll', 'lib\Standard.sn2' $stage           # as the build puts them next to the exe
Copy-Item 'package\config.ini' $stage
Copy-Item 'package\ambient\README.txt' "$stage\ambient"
Copy-Item 'package\voiceover\README.txt' "$stage\voiceover"
Copy-Item 'README.md', 'HORROR.md', 'VOICELINES.md', 'BUILD.md', '__README.txt' $stage   # __README.txt: The Hell 4's terms ask for it
Copy-Item 'Horror Local Co-op.bat' $stage
Copy-Item 'tools\local-coop.ps1' "$stage\tools"

$zip = Join-Path $PSScriptRoot "dist\$name.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path "$stage\*" -DestinationPath $zip
Remove-Item $stage -Recurse -Force
'{0}  ({1:N1} MB)' -f $zip, ((Get-Item $zip).Length / 1MB)
