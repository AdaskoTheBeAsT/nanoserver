Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

docker image tag adaskothebeast/nanoserver:iis-aspnet-x86 adaskothebeast/nanoserver:iis-aspnet-x86-11.0.1-ltsc2025-v3.0.1
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image tag adaskothebeast/nanoserver:iis-aspnet-x86 adaskothebeast/nanoserver:iis-aspnet-x86-11.0-ltsc2025-v3.0
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image tag adaskothebeast/nanoserver:iis-aspnet-x86 adaskothebeast/nanoserver:iis-aspnet-x86-11-ltsc2025-v3
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image push adaskothebeast/nanoserver:iis-aspnet-x86
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image push adaskothebeast/nanoserver:iis-aspnet-x86-11.0.1-ltsc2025-v3.0.1
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image push adaskothebeast/nanoserver:iis-aspnet-x86-11.0-ltsc2025-v3.0
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
docker image push adaskothebeast/nanoserver:iis-aspnet-x86-11-ltsc2025-v3
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
