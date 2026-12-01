# escape=`
ARG BASE_IMAGE=adaskothebeast/nanoserver:iis-netfx-x64-pure-4.8.1-ltsc2025-v3.0.0
FROM mcr.microsoft.com/dotnet/sdk:11.0-windowsservercore-ltsc2025 AS build

SHELL ["cmd", "/S", "/C"]
WORKDIR C:\src
COPY . .
RUN dotnet build HealthApi.csproj -c Release -o C:\out\bin `
    && copy /Y Web.config C:\out\Web.config

FROM ${BASE_IMAGE}

COPY --from=build ["C:/out/", "C:/inetpub/wwwroot/"]
RUN icacls C:\inetpub\wwwroot /grant "IIS_IUSRS:(OI)(CI)RX" /T /Q

