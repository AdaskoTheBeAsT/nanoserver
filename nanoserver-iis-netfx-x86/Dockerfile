# escape=`
# Use dotnet/framework/runtime:4.8.1-windowsservercore-ltsc2025 (not bare servercore or dotnet/sdk)
# so monthly .NET Framework 4.8.1 cumulative security updates (such as KB5137282 for CVE-2026-142748) are included.
FROM mcr.microsoft.com/dotnet/framework/runtime:4.8.1-windowsservercore-ltsc2025 AS installer

SHELL ["cmd", "/S", "/C"]

# Enable IIS + ASP.NET 4.8.1 in the Server Core installer stage to harvest 32-bit/64-bit inetsrv (w3wp.exe),
# ASP.NET 4.8.1 IIS configuration, and .NET Framework 4.8.1 registry keys for Nano Server.
RUN DISM /Online /Enable-Feature /All /FeatureName:IIS-WebServerRole /FeatureName:IIS-ASPNET45 /NoRestart `
    && mkdir C:\reg `
    && reg export "HKLM\SOFTWARE\Microsoft\NET Framework Setup" C:\reg\ndp64.reg /y `
    && reg export "HKLM\SOFTWARE\WOW6432Node\Microsoft\NET Framework Setup" C:\reg\ndp32.reg /y `
    && reg export "HKLM\SOFTWARE\WOW6432Node\Microsoft\.NETFramework" C:\reg\netfx32.reg /y `
    && reg export "HKLM\SOFTWARE\WOW6432Node\Microsoft\ASP.NET" C:\reg\aspnet32.reg /y `
    && reg export "HKLM\SYSTEM\CurrentControlSet\Services\ASP.NET_4.0.30319" C:\reg\aspnetsvc.reg /y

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

# Trim .NET Framework 4.8.1 to single-bitness x86, drop Server Core management/desktop bloat, and deduplicate Framework/GAC DLLs with relative symlinks.
COPY trim_netfx.ps1 C:\trim_netfx.ps1
RUN powershell -NoLogo -NoProfile -ExecutionPolicy Bypass -File C:\trim_netfx.ps1 -Arch x86 -OutputDir C:\netfx_trimmed

# Install IIS + WoW64 via online DISM Features on Demand and extract only the runtime delta (excluding schema/en-US replaced by Server Core).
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
    && C:\install\fod_transplant.exe extract C:\fod_base C:\fod_delta --exclude C:\Windows\System32\inetsrv\config\schema --exclude C:\Windows\System32\inetsrv\en-US

FROM mcr.microsoft.com/windows/nanoserver:ltsc2025

SHELL ["cmd", "/S", "/C"]
USER ContainerAdministrator
WORKDIR C:\install

COPY --from=fod-builder ["C:/fod_delta/files/", "C:/"]
COPY --from=fod-builder C:/fod_delta/reg_delta.bin C:/install/reg_delta.bin
COPY --from=installer ["C:/wow64_runtimes/", "C:/Windows/SysWOW64/"]
COPY --from=installer ["C:/netfx_trimmed/", "C:/Windows/Microsoft.NET/"]
COPY --from=installer ["C:/Windows/SysWOW64/mscoree.dll", "C:/Windows/SysWOW64/ucrtbase_clr0400.dll", "C:/Windows/SysWOW64/vcruntime140_clr0400.dll", "C:/Windows/SysWOW64/"]
COPY --from=installer ["C:/Windows/SysWOW64/inetsrv/", "C:/Windows/SysWOW64/inetsrv/"]
COPY --from=installer ["C:/Windows/System32/inetsrv/", "C:/Windows/System32/inetsrv/"]
COPY --from=installer ["C:/reg/", "C:/install/reg/"]
COPY sta-shim C:\install\sta-shim
COPY sta-shim/iis_service_monitor.exe C:/iis_service_monitor.exe

ENV TEMP="C:\Temp" TMP="C:\Temp"
RUN C:\install\sta-shim\fod_transplant.exe apply C:\install\reg_delta.bin `
    && (if exist C:\Windows\SysWOW64\ntdll.dll (echo WOW64 transplanted) else (echo WOW64 missing && exit /b 1)) `
    && (for %F in (msvbvm60.dll msvcr100.dll msvcp100.dll atl100.dll mfc100.dll mfc100u.dll msimg32.dll gdiplus.dll) do if not exist "C:\Windows\SysWOW64\%F" (echo Missing SysWOW64\%F && exit /b 1)) `
    && (if exist C:\Windows\System32\inetsrv\appcmd.exe (echo IIS transplanted) else (echo IIS/appcmd missing && exit /b 1)) `
    && reg import C:\install\reg\ndp64.reg `
    && reg import C:\install\reg\ndp32.reg `
    && reg import C:\install\reg\netfx32.reg `
    && reg import C:\install\reg\aspnet32.reg `
    && reg import C:\install\reg\aspnetsvc.reg `
    && reg copy "HKLM\SOFTWARE\Microsoft\InetStp" "HKLM\SOFTWARE\WOW6432Node\Microsoft\InetStp" /s /f `
    && C:\Windows\System32\inetsrv\appcmd.exe set config -section:applicationPools /applicationPoolDefaults.enable32BitAppOnWin64:true /applicationPoolDefaults.managedRuntimeVersion:v4.0 /applicationPoolDefaults.managedPipelineMode:Integrated `
    && C:\Windows\System32\inetsrv\appcmd.exe set apppool /apppool.name:DefaultAppPool /enable32BitAppOnWin64:true /managedRuntimeVersion:v4.0 /managedPipelineMode:Integrated `
    && (if exist C:\Windows\SysWOW64\inetsrv\w3wp.exe (echo 32-bit IIS worker present) else (echo 32-bit w3wp missing && exit /b 1)) `
    && (if exist C:\Windows\Microsoft.NET\Framework\v4.0.30319\clr.dll (echo 32-bit .NET Framework 4.8.1 present) else (echo .NET Framework 4.8.1 missing && exit /b 1)) `
    && reg query "HKLM\SOFTWARE\Microsoft\NET Framework Setup\NDP\v4\Full" /v Release `
    && del /Q C:\inetpub\wwwroot\* `
    && icacls C:\inetpub /inheritance:r /grant:r "NT AUTHORITY\SYSTEM:(OI)(CI)F" "BUILTIN\Administrators:(OI)(CI)F" "*S-1-5-32-545:(OI)(CI)RX" /Q `
    && icacls C:\inetpub\temp\apppools /inheritance:r /grant:r "NT AUTHORITY\SYSTEM:(OI)(CI)F" "BUILTIN\Administrators:(OI)(CI)F" "*S-1-5-32-568:(OI)(CI)RX" /Q `
    && icacls C:\Windows\System32\inetsrv\config /inheritance:r /grant:r "NT AUTHORITY\SYSTEM:(OI)(CI)F" "BUILTIN\Administrators:(OI)(CI)F" /Q `
    && icacls C:\Windows\System32\inetsrv\config\schema /grant "*S-1-5-32-545:(OI)(CI)RX" "*S-1-15-2-1:(OI)(CI)RX" "*S-1-15-2-2:(OI)(CI)RX" /Q `
    && icacls C:\inetpub\wwwroot /grant "IIS_IUSRS:(OI)(CI)RX" /T /Q `
    && C:\install\sta-shim\install_sta_shim.exe C:\install\sta-shim --require-wow64 `
    && (if not exist C:\Temp mkdir C:\Temp) `
    && icacls C:\Temp /grant "*S-1-5-32-545:(OI)(CI)M" "*S-1-5-32-568:(OI)(CI)M" /Q `
    && cd /d C:\ && rmdir /S /Q C:\install

WORKDIR C:\inetpub\wwwroot

EXPOSE 80

CMD ["C:\\iis_service_monitor.exe"]
