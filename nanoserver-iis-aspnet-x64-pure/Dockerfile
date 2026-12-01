# escape=`
ARG DOTNET_VERSION=11.0.0

FROM mcr.microsoft.com/dotnet/sdk:11.0-windowsservercore-ltsc2025 AS installer

ARG DOTNET_VERSION=11.0.0

SHELL ["cmd", "/S", "/C"]
WORKDIR C:\src
COPY RegisterAncm.cs ./

RUN dotnet publish RegisterAncm.cs -c Release --self-contained false -p:UseAppHost=false -o C:\ancm\tool

# Extract ASP.NET Core Module V2 (x64 only) in the SDK stage; Nano Server cannot run msiexec.
RUN curl.exe --fail --location --output C:\ancm.msi `
    https://builds.dotnet.microsoft.com/dotnet/aspnetcore/Runtime/%DOTNET_VERSION%/aspnetcoremodule_x64_en_v2_%DOTNET_VERSION%.msi `
    && start /wait msiexec.exe /a C:\ancm.msi /qn TARGETDIR=C:\ancm_extract `
    && mkdir C:\ancm\x64 C:\ancm\schema `
    && xcopy /E /I /Y "C:\ancm_extract\PFiles64\IIS\Asp.Net Core Module\V2" C:\ancm\x64 `
    && copy /Y "C:\ancm_extract\System64\inetsrv\config\schema\aspnetcore_schema_v2.xml" C:\ancm\schema\aspnetcore_schema_v2.xml

# Install pure-x64 IIS via online DISM Feature on Demand (no WOWSupport) and extract only the runtime file + registry delta.
FROM mcr.microsoft.com/windows/nanoserver:ltsc2025 AS fod-builder

SHELL ["cmd", "/S", "/C"]
USER ContainerAdministrator
WORKDIR C:\install

COPY sta-shim/fod_transplant.exe C:\install\fod_transplant.exe
COPY install_features.cmd C:\install\install_features.cmd

RUN C:\install\fod_transplant.exe snapshot C:\fod_base `
    && C:\install\install_features.cmd `
    && (sc stop TrustedInstaller >nul 2>&1 & sc stop wuauserv >nul 2>&1 & del /F /Q C:\Windows\Logs\CBS\*.log C:\Windows\Logs\DISM\*.log >nul 2>&1 & rmdir /S /Q C:\ProgramData\SoftwareDistribution C:\Windows\CbsTemp >nul 2>&1 & ver >nul)

# Complete post-reboot CBS servicing (ResolvePendingTransactions) while Winmgmt is running, then extract delta.
RUN DISM /Online /Get-Capabilities >nul `
    && (sc stop TrustedInstaller >nul 2>&1 & sc stop wuauserv >nul 2>&1 & net stop was /y >nul 2>&1 & net stop apphostsvc /y >nul 2>&1 & del /F /Q C:\Windows\Logs\CBS\*.log C:\Windows\Logs\DISM\*.log >nul 2>&1 & ver >nul) `
    && (if exist C:\Windows\WinSxS\pending.xml (echo CBS pending.xml still present && exit /b 1)) `
    && (if exist C:\Windows\System32\inetsrv\appcmd.exe (echo IIS installed) else (echo IIS/appcmd missing && exit /b 1)) `
    && C:\install\fod_transplant.exe extract C:\fod_base C:\fod_delta

FROM mcr.microsoft.com/windows/nanoserver:ltsc2025

ARG DOTNET_VERSION=11.0.0

SHELL ["cmd", "/S", "/C"]
USER ContainerAdministrator
WORKDIR C:\install

COPY --from=fod-builder ["C:/fod_delta/files/", "C:/"]
COPY --from=fod-builder C:/fod_delta/reg_delta.bin C:/install/reg_delta.bin
COPY --from=installer ["C:/ancm/x64/", "C:/Program Files/IIS/Asp.Net Core Module/V2/"]
COPY --from=installer C:/ancm/schema/aspnetcore_schema_v2.xml C:/Windows/System32/inetsrv/config/schema/aspnetcore_schema_v2.xml
COPY --from=installer C:/ancm/tool/ C:/install/ancm-tool/
COPY sta-shim C:\install\sta-shim
COPY sta-shim/iis_service_monitor.exe C:/iis_service_monitor.exe

ENV DOTNET_ROOT="C:\Program Files\dotnet"
ENV TEMP="C:\Temp" TMP="C:\Temp"
RUN C:\install\sta-shim\fod_transplant.exe apply C:\install\reg_delta.bin `
    && (if exist C:\Windows\System32\inetsrv\appcmd.exe (echo IIS transplanted) else (echo IIS/appcmd missing && exit /b 1)) `
    && mkdir "C:\Program Files\dotnet" `
    && curl.exe --fail --location --output aspnetcore-runtime.zip `
        https://builds.dotnet.microsoft.com/dotnet/aspnetcore/Runtime/%DOTNET_VERSION%/aspnetcore-runtime-%DOTNET_VERSION%-win-x64.zip `
    && tar.exe -xf aspnetcore-runtime.zip -C "C:\Program Files\dotnet" `
    && del aspnetcore-runtime.zip `
    && setx /M PATH "%PATH%;C:\Program Files\dotnet" `
    && reg add "HKLM\SOFTWARE\dotnet\Setup\InstalledVersions\x64" /v InstallLocation /t REG_SZ /d "C:\Program Files\dotnet\\" /f `
    && "C:\Program Files\dotnet\dotnet.exe" --info `
    && "C:\Program Files\dotnet\dotnet.exe" --list-runtimes `
    && "C:\Program Files\dotnet\dotnet.exe" C:\install\ancm-tool\RegisterAncm.dll `
    && C:\Windows\System32\inetsrv\appcmd.exe install module /name:AspNetCoreModuleV2 /image:"C:\Program Files\IIS\Asp.Net Core Module\V2\aspnetcorev2.dll" `
    && C:\Windows\System32\inetsrv\appcmd.exe unlock config /section:system.webServer/handlers `
    && C:\Windows\System32\inetsrv\appcmd.exe set config -section:applicationPools /applicationPoolDefaults.enable32BitAppOnWin64:false /applicationPoolDefaults.managedRuntimeVersion:"" `
    && C:\Windows\System32\inetsrv\appcmd.exe set apppool /apppool.name:DefaultAppPool /enable32BitAppOnWin64:false /managedRuntimeVersion:"" `
    && del /Q C:\inetpub\wwwroot\* `
    && mkdir C:\inetpub\wwwroot\logs `
    && icacls C:\inetpub /inheritance:r /grant:r "NT AUTHORITY\SYSTEM:(OI)(CI)F" "BUILTIN\Administrators:(OI)(CI)F" "*S-1-5-32-545:(OI)(CI)RX" /Q `
    && icacls C:\inetpub\temp\apppools /inheritance:r /grant:r "NT AUTHORITY\SYSTEM:(OI)(CI)F" "BUILTIN\Administrators:(OI)(CI)F" "*S-1-5-32-568:(OI)(CI)RX" /Q `
    && icacls C:\Windows\System32\inetsrv\config /inheritance:r /grant:r "NT AUTHORITY\SYSTEM:(OI)(CI)F" "BUILTIN\Administrators:(OI)(CI)F" /Q `
    && icacls C:\Windows\System32\inetsrv\config\schema /grant "*S-1-5-32-545:(OI)(CI)RX" "*S-1-15-2-1:(OI)(CI)RX" "*S-1-15-2-2:(OI)(CI)RX" /Q `
    && icacls C:\inetpub\wwwroot /grant "IIS_IUSRS:(OI)(CI)RX" /T /Q `
    && icacls C:\inetpub\wwwroot\logs /grant "IIS_IUSRS:(OI)(CI)M" /T /Q `
    && C:\install\sta-shim\install_sta_shim.exe C:\install\sta-shim `
    && (if not exist C:\Temp mkdir C:\Temp) `
    && icacls C:\Temp /grant "*S-1-5-32-545:(OI)(CI)M" "*S-1-5-32-568:(OI)(CI)M" /Q `
    && cd /d C:\ && rmdir /S /Q C:\install

WORKDIR C:\inetpub\wwwroot

EXPOSE 80

CMD ["C:\\iis_service_monitor.exe"]
