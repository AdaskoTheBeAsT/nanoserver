Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

docker run --rm adaskothebeast/nanoserver:iis-netfx-x64-pure-tests
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
