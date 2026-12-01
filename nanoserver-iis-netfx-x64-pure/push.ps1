Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

docker image tag adaskothebeast/nanoserver:iis-netfx-x64-pure adaskothebeast/nanoserver:iis-netfx-x64-pure-4.8.1-ltsc2025-v3.0.0
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image tag adaskothebeast/nanoserver:iis-netfx-x64-pure adaskothebeast/nanoserver:iis-netfx-x64-pure-4.8-ltsc2025-v3.0
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image tag adaskothebeast/nanoserver:iis-netfx-x64-pure adaskothebeast/nanoserver:iis-netfx-x64-pure-4-ltsc2025-v3
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image push adaskothebeast/nanoserver:iis-netfx-x64-pure
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image push adaskothebeast/nanoserver:iis-netfx-x64-pure-4.8.1-ltsc2025-v3.0.0
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image push adaskothebeast/nanoserver:iis-netfx-x64-pure-4.8-ltsc2025-v3.0
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image push adaskothebeast/nanoserver:iis-netfx-x64-pure-4-ltsc2025-v3
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
