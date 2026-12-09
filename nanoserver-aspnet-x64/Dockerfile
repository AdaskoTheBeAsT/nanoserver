# escape=`
FROM mcr.microsoft.com/windows/nanoserver:ltsc2025

ARG DOTNET_VERSION=11.0.1

SHELL ["cmd", "/S", "/C"]

USER ContainerAdministrator

WORKDIR C:\install

# Install ASP.NET Core 11 runtime (strict superset of Microsoft.NETCore.App), OS-level STA shim, and C:\Temp in one RUN layer.
ENV DOTNET_ROOT="C:\Program Files\dotnet"
ENV TEMP="C:\Temp" TMP="C:\Temp"
COPY sta-shim C:\install\sta-shim
RUN mkdir "C:\Program Files\dotnet" `
    && curl.exe --fail --location --output aspnetcore-runtime.zip `
        https://builds.dotnet.microsoft.com/dotnet/aspnetcore/Runtime/%DOTNET_VERSION%/aspnetcore-runtime-%DOTNET_VERSION%-win-x64.zip `
    && tar.exe -xf aspnetcore-runtime.zip -C "C:\Program Files\dotnet" `
    && del aspnetcore-runtime.zip `
    && setx /M PATH "%PATH%;C:\Program Files\dotnet" `
    && "C:\Program Files\dotnet\dotnet.exe" --info `
    && "C:\Program Files\dotnet\dotnet.exe" --list-runtimes `
    && C:\install\sta-shim\install_sta_shim.exe C:\install\sta-shim `
    && (if not exist C:\Temp mkdir C:\Temp) `
    && icacls C:\Temp /grant "*S-1-5-32-545:(OI)(CI)M" "*S-1-5-32-568:(OI)(CI)M" /Q `
    && cd /d C:\ && rmdir /S /Q C:\install

WORKDIR C:\app

ENV ASPNETCORE_URLS=http://+:8080
EXPOSE 8080

USER ContainerUser
