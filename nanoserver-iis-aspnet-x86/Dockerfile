# escape=`
ARG DOTNET_VERSION=11.0.0

FROM mcr.microsoft.com/dotnet/sdk:11.0-windowsservercore-ltsc2025 AS installer

ARG DOTNET_VERSION=11.0.0

SHELL ["cmd", "/S", "/C"]
WORKDIR C:\src
COPY RegisterAncm.cs ./

RUN dotnet publish RegisterAncm.cs -c Release --self-contained false -p:UseAppHost=false -o C:\ancm\tool

# Extract ASP.NET Core Module V2 in the SDK stage; Nano Server cannot run msiexec.
RUN curl.exe --fail --location --output C:\ancm.msi `
    https://builds.dotnet.microsoft.com/dotnet/aspnetcore/Runtime/%DOTNET_VERSION%/aspnetcoremodule_x64_en_v2_%DOTNET_VERSION%.msi `
    && start /wait msiexec.exe /a C:\ancm.msi /qn TARGETDIR=C:\ancm_extract `
    && mkdir C:\ancm\x64 C:\ancm\x86 C:\ancm\schema `
    && xcopy /E /I /Y "C:\ancm_extract\PFiles64\IIS\Asp.Net Core Module\V2" C:\ancm\x64 `
    && copy /Y "C:\ancm_extract\PFiles\IIS\Asp.Net Core Module\WowOnly\aspnetcorev2.dll" C:\ancm\x86\aspnetcorev2.dll `
    && (for /D %D in ("C:\ancm_extract\PFiles64\IIS\Asp.Net Core Module\V2\*") do mkdir "C:\ancm\x86\%~nxD" `
    && copy /Y "C:\ancm_extract\PFiles\IIS\Asp.Net Core Module\WowOnly\WowOnly\aspnetcorev2_outofprocess.dll" "C:\ancm\x86\%~nxD\aspnetcorev2_outofprocess.dll") `
    && copy /Y "C:\ancm_extract\System64\inetsrv\config\schema\aspnetcore_schema_v2.xml" C:\ancm\schema\aspnetcore_schema_v2.xml

# Download and extract 32-bit WoW64 runtime DLLs (VC++ 2010 SP1 KB2565063, VB6 6.00.9848, and Server Core GDI+/MSIMG32)
RUN mkdir C:\wow64_runtimes `
    && curl.exe --fail --location --output C:\wow64_runtimes\msvbvm60.dll `
        https://msdl.microsoft.com/download/symbols/msvbvm60.dll/5EA8E7BC15d000/msvbvm60.dll `
    && curl.exe --fail --location --output C:\vcredist_x86.exe `
        https://download.microsoft.com/download/1/6/5/165255E7-1014-4D0A-B094-B6A430A6BFFC/vcredist_x86.exe `
    && start /wait C:\vcredist_x86.exe /q /norestart `
    && del C:\vcredist_x86.exe `
    && (for %F in (msvcr100.dll msvcp100.dll atl100.dll mfc100.dll mfc100u.dll msimg32.dll) do copy /Y "C:\Windows\SysWOW64\%F" "C:\wow64_runtimes\%F" >nul) `
    && (for /D %G in ("C:\Windows\WinSxS\x86_microsoft.windows.gdiplus_6595b64144ccf1df_1.1.*") do copy /Y "%G\GdiPlus.dll" "C:\wow64_runtimes\gdiplus.dll" >nul)

# Install IIS + WoW64 via online DISM Features on Demand and extract only the runtime file + registry delta.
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
    && (if exist C:\Windows\SysWOW64\ntdll.dll (echo WOW64 installed) else (echo WOW64 missing && exit /b 1)) `
    && (if exist C:\Windows\System32\inetsrv\appcmd.exe (echo IIS installed) else (echo IIS/appcmd missing && exit /b 1)) `
    && C:\install\fod_transplant.exe extract C:\fod_base C:\fod_delta

FROM mcr.microsoft.com/windows/nanoserver:ltsc2025

ARG DOTNET_VERSION=11.0.0

SHELL ["cmd", "/S", "/C"]
USER ContainerAdministrator
WORKDIR C:\install

COPY --from=fod-builder ["C:/fod_delta/files/", "C:/"]
COPY --from=fod-builder C:/fod_delta/reg_delta.bin C:/install/reg_delta.bin
COPY --from=installer ["C:/wow64_runtimes/", "C:/Windows/SysWOW64/"]
COPY --from=installer ["C:/ancm/x64/", "C:/Program Files/IIS/Asp.Net Core Module/V2/"]
COPY --from=installer ["C:/ancm/x86/", "C:/Program Files (x86)/IIS/Asp.Net Core Module/V2/"]
COPY --from=installer C:/ancm/schema/aspnetcore_schema_v2.xml C:/Windows/System32/inetsrv/config/schema/aspnetcore_schema_v2.xml
COPY --from=installer C:/ancm/tool/ C:/install/ancm-tool/
COPY sta-shim C:\install\sta-shim
COPY sta-shim/iis_service_monitor.exe C:/iis_service_monitor.exe

ENV DOTNET_ROOT_X86="C:\Program Files (x86)\dotnet"
ENV TEMP="C:\Temp" TMP="C:\Temp"
RUN C:\install\sta-shim\fod_transplant.exe apply C:\install\reg_delta.bin `
    && (if exist C:\Windows\SysWOW64\ntdll.dll (echo WOW64 transplanted) else (echo WOW64 missing && exit /b 1)) `
    && (for %F in (msvbvm60.dll msvcr100.dll msvcp100.dll atl100.dll mfc100.dll mfc100u.dll msimg32.dll gdiplus.dll) do if not exist "C:\Windows\SysWOW64\%F" (echo Missing SysWOW64\%F && exit /b 1)) `
    && (if exist C:\Windows\System32\inetsrv\appcmd.exe (echo IIS transplanted) else (echo IIS/appcmd missing && exit /b 1)) `
    && mkdir "C:\Program Files (x86)\dotnet" `
    && curl.exe --fail --location --output aspnetcore-runtime.zip `
        https://builds.dotnet.microsoft.com/dotnet/aspnetcore/Runtime/%DOTNET_VERSION%/aspnetcore-runtime-%DOTNET_VERSION%-win-x86.zip `
    && tar.exe -xf aspnetcore-runtime.zip -C "C:\Program Files (x86)\dotnet" `
    && del aspnetcore-runtime.zip `
    && setx /M PATH "%PATH%;C:\Program Files (x86)\dotnet" `
    && reg add "HKLM\SOFTWARE\WOW6432Node\dotnet\Setup\InstalledVersions\x86" /v InstallLocation /t REG_SZ /d "C:\Program Files (x86)\dotnet\\" /f `
    && "C:\Program Files (x86)\dotnet\dotnet.exe" --info `
    && "C:\Program Files (x86)\dotnet\dotnet.exe" --list-runtimes `
    && "C:\Program Files (x86)\dotnet\dotnet.exe" C:\install\ancm-tool\RegisterAncm.dll `
    && C:\Windows\System32\inetsrv\appcmd.exe install module /name:AspNetCoreModuleV2 /image:"C:\Program Files\IIS\Asp.Net Core Module\V2\aspnetcorev2.dll" `
    && C:\Windows\System32\inetsrv\appcmd.exe unlock config /section:system.webServer/handlers `
    && C:\Windows\System32\inetsrv\appcmd.exe set config -section:applicationPools /applicationPoolDefaults.managedRuntimeVersion:"" `
    && C:\Windows\System32\inetsrv\appcmd.exe set apppool /apppool.name:DefaultAppPool /managedRuntimeVersion:"" `
    && del /Q C:\inetpub\wwwroot\* `
    && mkdir C:\inetpub\wwwroot\logs `
    && icacls C:\inetpub /inheritance:r /grant:r "NT AUTHORITY\SYSTEM:(OI)(CI)F" "BUILTIN\Administrators:(OI)(CI)F" "*S-1-5-32-545:(OI)(CI)RX" /Q `
    && icacls C:\inetpub\temp\apppools /inheritance:r /grant:r "NT AUTHORITY\SYSTEM:(OI)(CI)F" "BUILTIN\Administrators:(OI)(CI)F" "*S-1-5-32-568:(OI)(CI)RX" /Q `
    && icacls C:\Windows\System32\inetsrv\config /inheritance:r /grant:r "NT AUTHORITY\SYSTEM:(OI)(CI)F" "BUILTIN\Administrators:(OI)(CI)F" /Q `
    && icacls C:\Windows\System32\inetsrv\config\schema /grant "*S-1-5-32-545:(OI)(CI)RX" "*S-1-15-2-1:(OI)(CI)RX" "*S-1-15-2-2:(OI)(CI)RX" /Q `
    && icacls C:\inetpub\wwwroot /grant "IIS_IUSRS:(OI)(CI)RX" /T /Q `
    && icacls C:\inetpub\wwwroot\logs /grant "IIS_IUSRS:(OI)(CI)M" /T /Q `
    && C:\install\sta-shim\install_sta_shim.exe C:\install\sta-shim --require-wow64 `
    && (if not exist C:\Temp mkdir C:\Temp) `
    && icacls C:\Temp /grant "*S-1-5-32-545:(OI)(CI)M" "*S-1-5-32-568:(OI)(CI)M" /Q `
    && cd /d C:\ && rmdir /S /Q C:\install

WORKDIR C:\inetpub\wwwroot

EXPOSE 80

CMD ["C:\\iis_service_monitor.exe"]
