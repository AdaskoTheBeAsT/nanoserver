# escape=`
FROM mcr.microsoft.com/dotnet/sdk:11.0-windowsservercore-ltsc2025 AS installer

SHELL ["cmd", "/S", "/C"]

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

# Install WoW64 via online DISM Features on Demand, resolve CBS transactions, and extract only the runtime delta
# so WinSxS, CBS logs, SoftwareDistribution, and servicing caches stay discarded in this builder stage.
FROM mcr.microsoft.com/windows/nanoserver:ltsc2025 AS fod-builder

SHELL ["cmd", "/S", "/C"]
USER ContainerAdministrator
WORKDIR C:\install

COPY sta-shim/fod_transplant.exe C:\install\fod_transplant.exe
COPY install_capabilities.cmd C:\install\install_capabilities.cmd

RUN C:\install\fod_transplant.exe snapshot C:\fod_base `
    && C:\install\install_capabilities.cmd `
    && (sc stop TrustedInstaller >nul 2>&1 & sc stop wuauserv >nul 2>&1 & del /F /Q C:\Windows\Logs\CBS\*.log C:\Windows\Logs\DISM\*.log >nul 2>&1 & rmdir /S /Q C:\ProgramData\SoftwareDistribution C:\Windows\CbsTemp >nul 2>&1 & ver >nul)

# Complete post-reboot CBS servicing (ResolvePendingTransactions) while Winmgmt is running, then extract the runtime file + registry delta.
RUN DISM /Online /Get-Capabilities >nul `
    && (sc stop TrustedInstaller >nul 2>&1 & sc stop wuauserv >nul 2>&1 & del /F /Q C:\Windows\Logs\CBS\*.log C:\Windows\Logs\DISM\*.log >nul 2>&1 & ver >nul) `
    && (if exist C:\Windows\WinSxS\pending.xml (echo CBS pending.xml still present && exit /b 1)) `
    && (if exist C:\Windows\SysWOW64\ntdll.dll (echo WOW64 installed) else (echo WOW64 missing && exit /b 1)) `
    && C:\install\fod_transplant.exe extract C:\fod_base C:\fod_delta

FROM mcr.microsoft.com/windows/nanoserver:ltsc2025

ARG DOTNET_VERSION=11.0.1

SHELL ["cmd", "/S", "/C"]
USER ContainerAdministrator
WORKDIR C:\install

COPY --from=fod-builder ["C:/fod_delta/files/", "C:/"]
COPY --from=fod-builder C:/fod_delta/reg_delta.bin C:/install/reg_delta.bin
COPY --from=installer ["C:/wow64_runtimes/", "C:/Windows/SysWOW64/"]
COPY sta-shim C:\install\sta-shim

# Apply FoD registry delta, install x86 ASP.NET Core 11 runtime (strict superset of Microsoft.NETCore.App),
# install OS-level STA shim (x64 + x86), and create C:\Temp in one RUN layer.
ENV DOTNET_ROOT_X86="C:\Program Files (x86)\dotnet"
ENV TEMP="C:\Temp" TMP="C:\Temp"
RUN C:\install\sta-shim\fod_transplant.exe apply C:\install\reg_delta.bin `
    && (if exist C:\Windows\SysWOW64\ntdll.dll (echo WOW64 transplanted) else (echo WOW64 missing && exit /b 1)) `
    && (for %F in (msvbvm60.dll msvcr100.dll msvcp100.dll atl100.dll mfc100.dll mfc100u.dll msimg32.dll gdiplus.dll) do if not exist "C:\Windows\SysWOW64\%F" (echo Missing SysWOW64\%F && exit /b 1)) `
    && mkdir "C:\Program Files (x86)\dotnet" `
    && curl.exe --fail --location --output aspnetcore-runtime.zip `
        https://builds.dotnet.microsoft.com/dotnet/aspnetcore/Runtime/%DOTNET_VERSION%/aspnetcore-runtime-%DOTNET_VERSION%-win-x86.zip `
    && tar.exe -xf aspnetcore-runtime.zip -C "C:\Program Files (x86)\dotnet" `
    && del aspnetcore-runtime.zip `
    && setx /M PATH "%PATH%;C:\Program Files (x86)\dotnet" `
    && "C:\Program Files (x86)\dotnet\dotnet.exe" --info `
    && "C:\Program Files (x86)\dotnet\dotnet.exe" --list-runtimes `
    && C:\install\sta-shim\install_sta_shim.exe C:\install\sta-shim --require-wow64 `
    && (if not exist C:\Temp mkdir C:\Temp) `
    && icacls C:\Temp /grant "*S-1-5-32-545:(OI)(CI)M" "*S-1-5-32-568:(OI)(CI)M" /Q `
    && cd /d C:\ && rmdir /S /Q C:\install

WORKDIR C:\app

ENV ASPNETCORE_URLS=http://+:8080
EXPOSE 8080

USER ContainerUser
