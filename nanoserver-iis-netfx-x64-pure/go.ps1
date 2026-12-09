Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$rootShimDir = Join-Path (Split-Path $PSScriptRoot -Parent) "sta-shim"
$localShimDir = Join-Path $PSScriptRoot "sta-shim"
$payloads = @(
    "nanoserver_sta_shim_x86.dll", "nanoserver_sta_shim_x64.dll",
    "olepro32_x86.dll", "olepro32_x64.dll",
    "comsvcs_x86.dll", "comsvcs_x64.dll",
    "mtxdm_x86.dll", "mtxdm_x64.dll",
    "install_sta_shim.exe", "iis_service_monitor.exe", "fod_transplant.exe"
)
if (@($payloads | Where-Object { -not (Test-Path -LiteralPath (Join-Path $rootShimDir $_)) }).Count -gt 0) {
    & (Join-Path $rootShimDir "build_shim.ps1")
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
if (-not (Test-Path -LiteralPath $localShimDir)) {
    New-Item -ItemType Directory -Path $localShimDir -Force | Out-Null
}
Copy-Item -Path ($payloads | ForEach-Object { Join-Path $rootShimDir $_ }) -Destination $localShimDir -Force
Copy-Item -LiteralPath (Join-Path $rootShimDir "trim_netfx.ps1") -Destination (Join-Path $PSScriptRoot "trim_netfx.ps1") -Force

Push-Location $PSScriptRoot
try {
    docker build --pull -t adaskothebeast/nanoserver:iis-netfx-x64-pure .
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
} finally {
    Pop-Location
}
