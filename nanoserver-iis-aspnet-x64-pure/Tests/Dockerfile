# escape=`
ARG BASE_IMAGE=adaskothebeast/nanoserver:iis-aspnet-x64-pure-11.0.0-ltsc2025-v3.0.0
FROM mcr.microsoft.com/dotnet/sdk:11.0-windowsservercore-ltsc2025 AS build

SHELL ["cmd", "/S", "/C"]
WORKDIR C:\src
COPY global.json Directory.Build.props ./
COPY native ./native/
COPY AdaskoTheBeAsT.Interop.COM.Test ./AdaskoTheBeAsT.Interop.COM.Test/
RUN dotnet build AdaskoTheBeAsT.Interop.COM.Test\AdaskoTheBeAsT.Interop.COM.Test.csproj -c Release -f net11.0 -p:Platform=x64 -o C:\out

FROM ${BASE_IMAGE}

USER ContainerAdministrator
WORKDIR C:\tests
COPY --from=build ["C:/out/", "C:/tests/"]
COPY run_all_modes.cmd C:\tests\run_all_modes.cmd
RUN copy /Y C:\tests\vcruntime*.dll C:\Windows\System32\ >nul `
    && copy /Y C:\tests\ucrtbased.dll C:\Windows\System32\ >nul

ENTRYPOINT ["cmd", "/S", "/C", "C:\\tests\\run_all_modes.cmd"]
