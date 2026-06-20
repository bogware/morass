# Builds a Windows installer for Morass.
#
# Prefers Inno Setup (iscc.exe) to produce a proper .exe installer; if Inno
# Setup isn't available it falls back to a portable .zip so the release step
# always has something to ship.
#
# Optional signing: set $env:WINDOWS_CERT_PFX_BASE64 and $env:WINDOWS_CERT_PASSWORD
# to sign the installer (see docs/RELEASING.md).

$ErrorActionPreference = "Stop"

$Product   = "Morass"
$Root      = (Resolve-Path "$PSScriptRoot\..\..").Path
$Artefacts = Join-Path $Root "build\$Product`_artefacts\Release"
$Dist      = Join-Path $Root "dist"

# Prefer the CI-exported tag version; fall back to git describe, then 0.0.0.
$Version = $env:MORASS_VERSION
if (-not [string]::IsNullOrWhiteSpace($Version)) { $Version = $Version -replace '^v', '' }
if ([string]::IsNullOrWhiteSpace($Version)) {
    try   { $Version = (git describe --tags --always).TrimStart("v") }
    catch { $Version = "0.0.0" }
}
if ([string]::IsNullOrWhiteSpace($Version)) { $Version = "0.0.0" }

New-Item -ItemType Directory -Force -Path $Dist | Out-Null

$Vst3 = Join-Path $Artefacts "VST3\$Product.vst3"
$Standalone = Join-Path $Artefacts "Standalone\$Product.exe"

Write-Host "==> Packaging $Product $Version"

$iscc = Get-Command iscc.exe -ErrorAction SilentlyContinue
if ($null -ne $iscc) {
    Write-Host "==> Building installer with Inno Setup"
    & $iscc.Source `
        "/DAppVersion=$Version" `
        "/DSourceRoot=$Artefacts" `
        "/DOutputDir=$Dist" `
        (Join-Path $PSScriptRoot "installer.iss")
}
else {
    Write-Host "==> Inno Setup not found — producing portable .zip fallback"
    $stage = Join-Path $env:TEMP "morass-stage"
    Remove-Item -Recurse -Force $stage -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force -Path $stage | Out-Null

    if (Test-Path $Vst3)       { Copy-Item -Recurse $Vst3 $stage }
    if (Test-Path $Standalone) { Copy-Item $Standalone $stage }

    $zip = Join-Path $Dist "$Product-$Version-windows.zip"
    if (Test-Path $zip) { Remove-Item $zip }
    Compress-Archive -Path "$stage\*" -DestinationPath $zip
}

# --- Optional code-signing ----------------------------------------------
if ($env:WINDOWS_CERT_PFX_BASE64) {
    Write-Host "==> Signing installer"
    $pfx = Join-Path $env:TEMP "cert.pfx"
    [IO.File]::WriteAllBytes($pfx, [Convert]::FromBase64String($env:WINDOWS_CERT_PFX_BASE64))
    Get-ChildItem $Dist -Filter *.exe | ForEach-Object {
        signtool sign /f $pfx /p $env:WINDOWS_CERT_PASSWORD /tr http://timestamp.digicert.com /td sha256 /fd sha256 $_.FullName
    }
    Remove-Item $pfx -Force
}
else {
    Write-Host "==> WINDOWS_CERT_PFX_BASE64 not set — skipping signing (unsigned build)"
}

Write-Host "==> Done:"
Get-ChildItem $Dist
