param(
    [string]$BuildDir = "build-win",
    [string]$StageDir = "dist\windows-staged",
    [string]$MpvBinDir = $env:MPV_BIN_DIR
)

$ErrorActionPreference = "Stop"
$Version = (Get-Content -Raw "VERSION").Trim()
if ([string]::IsNullOrWhiteSpace($Version)) {
    throw "Failed to read VERSION file."
}

New-Item -ItemType Directory -Force -Path "dist" | Out-Null
if (Test-Path $StageDir) {
    Remove-Item -Recurse -Force $StageDir
}
New-Item -ItemType Directory -Force -Path $StageDir | Out-Null

$ExePath = Join-Path $BuildDir "memiplayer.exe"
if (-not (Test-Path $ExePath)) {
    throw "Missing built binary at $ExePath"
}

Copy-Item $ExePath (Join-Path $StageDir "memiplayer.exe")
Copy-Item "LICENSE" (Join-Path $StageDir "LICENSE.txt")
Copy-Item "NOTICE" (Join-Path $StageDir "NOTICE.txt")

$WinDeployQt = Get-Command "windeployqt.exe" -ErrorAction SilentlyContinue
if ($WinDeployQt) {
    & $WinDeployQt.Source --release --no-translations --no-opengl-sw (Join-Path $StageDir "memiplayer.exe")
}

if ($MpvBinDir -and (Test-Path $MpvBinDir)) {
    Get-ChildItem -Path $MpvBinDir -Filter "*.dll" | ForEach-Object {
        Copy-Item $_.FullName $StageDir -Force
    }
}

$ZipPath = "dist\MeMiPlayer_${Version}_win64.zip"
if (Test-Path $ZipPath) {
    Remove-Item -Force $ZipPath
}
Compress-Archive -Path "$StageDir\*" -DestinationPath $ZipPath

$MakeNsis = Get-Command "makensis.exe" -ErrorAction SilentlyContinue
if (-not $MakeNsis -and (Test-Path "${env:ProgramFiles(x86)}\NSIS\makensis.exe")) {
    $MakeNsis = Get-Command "${env:ProgramFiles(x86)}\NSIS\makensis.exe"
}
if ($MakeNsis) {
    & $MakeNsis.Source "/DAPP_VERSION=$Version" "/DDIST_DIR=$StageDir" "/DOUT_FILE=dist\MeMiPlayer_${Version}_win64-setup.exe" "packaging\windows\installer.nsi"
} else {
    Write-Warning "makensis.exe not found; skipped NSIS .exe setup generation."
}

Get-ChildItem "dist" | Format-Table Name, Length
