# XCL work portable packaging: copy exe -> windeployqt -> zip (keeps live data/ out of the zip)
param(
    [string]$Qt = 'C:\Qt\6.12.0\msvc2022_64',
    [string]$BuildDir = '',
    [string]$OutDir = ''
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (-not $BuildDir) { $BuildDir = Join-Path $root 'build' }
if (-not $OutDir) { $OutDir = Join-Path $root 'dist' }
$exe = Join-Path $BuildDir 'XCL-Work.exe'
if (-not (Test-Path $exe)) { throw "XCL-Work.exe not found at $exe - build first (cmake --build)" }
$version = (Get-Content (Join-Path $root 'VERSION') -Raw).Trim()
$stage = Join-Path $OutDir 'XCL-Work'
$data = Join-Path $stage 'data'
$backup = Join-Path $OutDir '_data_keep'
# Keep the user's live data (accounts / settings / skins) while rebuilding the portable folder.
if (Test-Path $backup) { Remove-Item $backup -Recurse -Force }
if (Test-Path $data) { Move-Item $data $backup }
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Path $stage -Force | Out-Null
Copy-Item $exe $stage
Copy-Item (Join-Path $root 'README.md'), (Join-Path $root 'VERSION'), (Join-Path $root 'LICENSE') $stage
$windeploy = Join-Path $Qt 'bin\windeployqt.exe'
if (-not (Test-Path $windeploy)) { throw "windeployqt not found: $windeploy" }
& $windeploy --release --no-translations --no-system-d3d-compiler --no-opengl-sw (Join-Path $stage 'XCL-Work.exe') | Out-Null
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed (exit $LASTEXITCODE)" }

$zip = Join-Path $OutDir "XCL-Work-$version-x64.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path $stage -DestinationPath $zip -CompressionLevel Optimal
if (Test-Path $backup) { Move-Item $backup $data }
$item = Get-Item $zip
$hash = (Get-FileHash $zip -Algorithm SHA256).Hash
Write-Host "XCL work $version packaged:"
Write-Host "  dir: $stage"
Write-Host "  zip: $($item.FullName)"
Write-Host "  size: $($item.Length) bytes"
Write-Host "  sha256: $hash"
