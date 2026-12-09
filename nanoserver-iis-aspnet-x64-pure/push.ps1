Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

docker image tag adaskothebeast/nanoserver:iis-aspnet-x64-pure adaskothebeast/nanoserver:iis-aspnet-x64-pure-11.0.1-ltsc2025-v3.0.1
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image tag adaskothebeast/nanoserver:iis-aspnet-x64-pure adaskothebeast/nanoserver:iis-aspnet-x64-pure-11.0-ltsc2025-v3.0
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image tag adaskothebeast/nanoserver:iis-aspnet-x64-pure adaskothebeast/nanoserver:iis-aspnet-x64-pure-11-ltsc2025-v3
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image push adaskothebeast/nanoserver:iis-aspnet-x64-pure
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image push adaskothebeast/nanoserver:iis-aspnet-x64-pure-11.0.1-ltsc2025-v3.0.1
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image push adaskothebeast/nanoserver:iis-aspnet-x64-pure-11.0-ltsc2025-v3.0
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image push adaskothebeast/nanoserver:iis-aspnet-x64-pure-11-ltsc2025-v3
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
