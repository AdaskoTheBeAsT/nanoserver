# 🚀 Windows Nano Server 2025 — IIS 10, ASP.NET Core 11 & .NET Framework 4.8.1 (`x86` & `x64`)

**Run the "impossible" .NET workloads on Windows Nano Server 2025 (`ltsc2025`).**

This README describes the **`3.0.2`** **8-flavour** release configuration (December 2026 out-of-band security rebuild). See [what's new in `3.0.2`](#whats-new-in-v302), [what's new in `3.0.1`](#whats-new-in-v301), [Image Size Optimization Architecture & Measured Results](#-image-size-optimization-architecture--measured-results), [what's new in `3.0.0`](#whats-new-in-v300), [what changed in `2.2.1`](#whats-new-in-v221), [what changed in `2.1.0`](#whats-new-in-v210), [what changed in `2.0.0`](#whats-new-in-v200), and [what changed in `1.8.0`](#whats-new-in-v180).

This repository provides community-maintained, reusable **Nano Server 2025 base images** (and sample `HealthApi` apps) published to a single unified Docker Hub repository (**`adaskothebeast/nanoserver`**) for the exact .NET scenarios where Microsoft's official images normally force you onto massive **5–8 GB Windows Server Core** containers:

- ⚡ **32-bit (`x86`) & 64-bit (`x64`) ASP.NET Core 11** — Self-hosted **Kestrel** with the built-in COM STA & Win32 message-queue shim (**610 MB – 706 MB**)
- 🌐 **32-bit (`x86`), Hybrid `x64` (w/ WoW64), & Pure `x64` ASP.NET Core 11 on IIS 10** — **`OutOfProcess`** on x86 and **`InProcess`** or **`OutOfProcess`** on x64 via ANCM V2 (**619 MB – 722 MB**)
- 🏛️ **32-bit (`x86`), Hybrid `x64` (w/ WoW64), & Pure `x64` Full .NET Framework 4.8.1 (`net481`) on IIS 10** — Full `System.Web` / ASP.NET Web API / MVC / WebForms (**625 MB – 728 MB**)

---

## 🏆 The Backstory: Asking Microsoft for 32-bit Nano Server ([`microsoft/Windows-Containers#118`](https://github.com/microsoft/Windows-Containers/issues/118))

Back in 2022, when Microsoft's Windows Containers team asked in [**`microsoft/Windows-Containers#118` (*Add 32-bit x86 Support for Nanoserver*)**](https://github.com/microsoft/Windows-Containers/issues/118) what real-world workloads needed 32-bit (`x86`) support on Nano Server, I ([**@AdaskoTheBeAsT**](https://github.com/AdaskoTheBeAsT)) made the case for the .NET ecosystem:

> *"In industries like HVAC, component manufacturers for water heaters, coolers, fans, etc. provide their calculation libraries as `x86`-only DLLs — plain native DLLs and COM libraries written in VB, C++, Delphi, or even PowerBasic. Putting a modern .NET Web API / worker facade on top of them inside slim Windows containers scaled across a message bus or load balancer is the natural modernization path — but being forced onto a ~5 GB Windows Server Core image is way too heavy for a simple worker or API container."*

Microsoft listened and introduced **Nano Server Features on Demand** (`Microsoft.NanoServer.Datacenter.WOWSupport` and `Microsoft.NanoServer.IIS`) in **Windows Server 2025 (`ltsc2025`)** ([announcement blog](https://techcommunity.microsoft.com/blog/containers/discover-the-new-era-of-windows-server-2025-nano-server-containers/4413060)).

However, turning those raw OS capabilities into **ready-to-use .NET & IIS containers** still required solving offline CBS/DISM package dependencies, installerless ANCM V2 registration, and `.NET Framework 4.8.1` (`x86` & `x64`) CLR transplantation. **These images target the headless scenarios below. Validate the exact native API surface your application uses before deployment.**

---

## 💡 Why .NET Developers Will Love These Containers (Value Proposition)

If you have ever tried to containerize a real-world enterprise .NET application on Windows, you have probably hit the **"Server Core Wall"**:

> *"We have one 32-bit native DLL"* ➡️ **Forced onto 5+ GB Windows Server Core.**  
> *"We need IIS `web.config`, virtual directories, or ANCM"* ➡️ **Forced onto 5+ GB Windows Server Core.**  
> *"Our app is still on .NET Framework 4.8.1 (`System.Web`)"* ➡️ **Forced onto 7+ GB Windows Server Core.**

### ❤️ What You Get Instead

- 🪶 **85%–90% Smaller Image Footprint vs. Windows Server Core:**
  - `mcr.microsoft.com/windows/servercore:ltsc2025` starts at **4.85 GB** *before* adding IIS, .NET Framework 4.8.1, or ASP.NET Core (which pushes images to **5.5–8 GB**).
  - Using multi-stage FoD transplantation and single-bitness `.NET Framework` trimming with relative NTFS symlinks, **all 8 Nano Server 2025 images weigh just 610 MB – 728 MB** (only **124 MB – 242 MB** above the bare 486 MB `nanoserver:ltsc2025` OS base) — saving gigabytes on every CI/CD pull and AKS/ECS node.
- ⚡ **Dramatically Faster CI/CD Builds & Cold Starts:**
  - Because the heavy OS feature installation (`IIS`, `WOWSupport`, `ANCM V2`, `.NET 11` / `.NET Framework 4.8.1`) is baked into a **pre-built Base Host Image**, your application `Dockerfile` only copies your compiled `bin/` output. App container builds finish in **seconds**, not minutes.
- 🔌 **32-bit (`x86`) Native Interop Without the Bloated OS:**
  - Need to P/Invoke a legacy 32-bit C/C++/Delphi/PowerBasic DLL, hardware SDK, calculation engine, or x86 driver from ASP.NET Core 11 or .NET Framework 4.8.1? The **WoW64 subsystem (`SysWOW64`)** is pre-installed and ready.
- 🌐 **Real IIS 10 + ANCM V2 on Nano Server:**
  - Keep your existing `web.config`, IIS application pools, `InProcess` / `OutOfProcess` ANCM V2 hosting, and classic `System.Web` pipeline (`Integrated` mode) running inside a minimal Nano Server container.
- 🔒 **Smaller Attack Surface & Less Memory Overhead:**
  - Nano Server strips out GUI subsystems, MSI installers, and unnecessary background services, giving your .NET APIs lower idle RAM usage and a hardened production footprint.

---

## 🧩 What Technical Roadblocks Does This Solve?

Out of the box, `mcr.microsoft.com/windows/nanoserver:ltsc2025` **cannot** run any of the workloads above because:

| Roadblock on Standard Nano Server 2025 | How This Repository Solves It |
| :--- | :--- |
| ❌ **No 32-bit (`x86` / WoW64) subsystem** (`SysWOW64` is missing, so 32-bit processes immediately fail to launch) | Installs `Microsoft.NanoServer.Datacenter.WOWSupport` (with online Windows Updates) in a disposable `fod-builder` stage, completes pending CBS servicing, and transplants only the ~84 MB runtime file + registry delta via `fod_transplant.exe` into a clean final `nanoserver:ltsc2025` stage. |
| ❌ **No IIS 10 included** | Installs `Microsoft.NanoServer.IIS` (with online Windows Updates) in `fod-builder`, transplants only the ~7 MB IIS runtime file + registry delta into the clean final stage, restores IIS ACLs, and monitors `WAS` and `W3SVC` in the foreground via `iis_service_monitor.exe`. Available in both **Hybrid x64** (with WoW64) and **Pure x64** (without WoW64) flavours. |
| ❌ **No `msiexec` or `netsh` to install ASP.NET Core Hosting Bundle (ANCM V2)** | ✅ Extracts `aspnetcoremodule_x64_en_v2.msi` in a builder stage and uses a standalone C# tool (`dotnet RegisterAncm.dll`) to register `aspnetcorev2.dll` and inject the `system.webServer/aspNetCore` schema into `applicationHost.config`. |
| ❌ **No Full .NET Framework 4.8.1 (`net481`) or `System.Web`** | ✅ Transplants a single-bitness, aggressively trimmed `C:\Windows\Microsoft.NET` (`Framework64`+`GAC_64` for x64 or `Framework`+`GAC_32` for x86, plus `GAC_MSIL` with 210 relative NTFS symlinks via `trim_netfx.ps1`), native CLR CRT forwarders (`mscoree.dll`, `ucrtbase_clr0400.dll`, `vcruntime140_clr0400.dll`, `vcruntime140_1_clr0400.dll`), `inetsrv`, and NDP/ASP.NET registry hives from Server Core into Nano Server (~107–114 MB vs. ~475 MB untrimmed). |
| ❌ **No Single-Threaded Apartment (`STA` / `COINIT_APARTMENTTHREADED`) or Win32 message queue** (desktop window APIs required by COM are omitted) | Installs a native user-mode STA & Win32 message-queue shim (`nanoserver_sta_shim.dll`, 32-bit & 64-bit) into `System32` and `SysWOW64` via `user32.dll` / `ole32.dll` / `gdi32.dll` / `comctl32.dll` / `shell32.dll` / `winmm.dll` forwarders for scoped headless COM and message pumping (toggleable via `NANOSERVER_DISABLE_STA_SHIM=1`). See [current qualification results and limits](docs/plan-2026-11-14.md), [historical validation](docs/roundtable-fix-validation.md), and [benchmarks](docs/benchmarks/README.md). |
| ❌ **No 32-bit Visual Basic 6 (`msvbvm60.dll`) runtime, legacy DDE/GDI/OLE1 PE exports, ANSI windowing, or registration-free `IDispatch` TypeLib marshaling** | ✅ Pre-installs `msvbvm60.dll` in `SysWOW64` across all 5 WoW64-enabled images, adds 35 missing `user32.dll` (DDE), `gdi32.dll`, and `ole32.dll` forwarder exports, provides ANSI window/class/message/clipboard and headless 96-DPI GDI device-context shims, and hooks `oleaut32.dll` (`SxsOleAut32RedirectTypeLibrary`) to resolve embedded `TYPELIB` resources in-memory without `HKCR\TypeLib` registry keys or `sxs.dll`. |
| ❌ **No 32-bit Visual C++ 10.0 / MFC 10.0 (`mfc100u.dll`, `mfc100.dll`, `atl100.dll`, `msvcr100.dll`, `msvcp100.dll`), `gdiplus.dll`, or `msimg32.dll` runtimes, missing GDI path/transform/metafile exports, or broken `shell32.dll` forwarders (`windows.storage.dll.*`)** | ✅ Pre-installs the 32-bit VC++ 10.0 / MFC 10.0 runtime suite, `msimg32.dll`, and `gdiplus.dll` into `SysWOW64` across all 5 WoW64-enabled images, adds 46 missing `gdi32.dll` (40 exports), `user32.dll` (`MapVirtualKeyExA`), `shell32.dll` (`SHGetPathFromIDListW`, `DragQueryFileW`, `SHGetSpecialFolderLocation`), `winspool.drv` (`GetJobA`), and `winmm.dll` (`PlaySoundA`) exports, redirects broken `shell32.dll` forwarders (`windows.storage.dll.*`) to `nanoserver_sta_shim.dll`, and removes `SHELL32` and `gdiplus` from `KnownDLLs`. |
| ❌ **No Embarcadero / Borland Delphi VCL (`Vcl.Forms`, `Vcl.Controls`, `Vcl.Graphics`, `Winapi.FlatSB`, `Winapi.MMSystem`) PE exports, headless display monitor (`EnumDisplayMonitors` / `GetMonitorInfo`), or per-monitor DPI (`SHCore!GetDpiForMonitor`)** | ✅ Adds 22 missing Delphi VCL forwarder exports across `gdi32.dll` (`CopyEnhMetaFileW`, `GetEnhMetaFileDescriptionA/W`, `GetTextCharacterExtra`), `user32.dll` (`LoadCursorFromFileA/W`, `SetGestureConfig`), `ole32.dll` (`IsEqualGUID`), `comctl32.dll` (12 `FlatSB_*` exports), and `winmm.dll` (`sndPlaySoundA/W` alongside `PlaySoundA`), implements 11 headless monitor and 96-DPI exports (`EnumDisplayMonitors`, `MonitorFromPoint/Rect/Window`, `GetMonitorInfoA/W`, `GetSystemMetricsForDpi`, `GetDpiForMonitor/Internal/System/Window`) for a synthetic `1024x768` primary monitor, and hooks `SHCore.dll` delay-load tables so Delphi VCL `TScreen` and `TCustomForm` initialize cleanly without `STATUS_INTEGER_DIVIDE_BY_ZERO`. |

---

## 📦 All 8 Flavours at a Glance

### Legacy calculation compatibility (1.7.0)

The source shim now supplies the missing `kernel32!_hread` export used by PowerBASIC,
and routes `RegisterWindowMessageA/W`, `MsgWaitForMultipleObjects`, and `CreateRectRgn`
through the existing headless implementations. `_hread` uses real file I/O, including
reads larger than 64 KiB. `QueryActCtxW` delegates to KernelBase and converts only
`ERROR_INVALID_FUNCTION` to `ERROR_CALL_NOT_IMPLEMENTED`, allowing MFC's existing
unsupported-SxS fallback. It does not fabricate an activation context. The installer
patches only lazy compatibility exports in the existing `forwarders\kernel32.dll`;
it does not inject a shim import into kernel32,
create a root kernel32 DLL, or change kernel32 KnownDLL registration.

Registered messages share the bounded, process-local clipboard-format table. This
does not implement cross-process window messaging. Rectangle regions follow the
existing synthetic, non-rendering GDI convention, not geometric region operations.
`CreatePalette`, `SelectPalette`, and `GetDIBits` likewise support headless startup:
bitmap reads return blank pixels, not rendered images.

Current-thread `WH_CBT` creation hooks support ANSI/Unicode callbacks, chaining,
creation veto, and MFC attachment before `WM_NCCREATE`. Current-thread
`WH_GETMESSAGE` hooks receive retrieved queue messages before `PeekMessage`
or `GetMessage` returns, including when a peek leaves the message queued.
This lets Qt deliver posted events across repeated wkhtmltox conversions.
Global/cross-thread hooks,
other CBT events, and hook-driven geometry changes are not implemented.
`CreateDialogIndirectParamA/W` parses standard and extended templates, creates
child controls, stores `DWLP_DLGPROC`, and dispatches `WM_INITDIALOG` after creation.
`DefDlgProcA/W`, `GetDlgItem`, `GetDlgCtrlID`, and `MapDialogRect` support this
modeless lifecycle. Layout uses fixed 8-by-16 headless font metrics; menus, modal
dialog loops, full control behavior, and interactive rendering are not provided.

Real-import native regressions cover both dialog formats and ANSI/Unicode entry
points, CBT subclassing, `WH_GETMESSAGE` chaining and nested retrieval,
creation data, message results, child cleanup, and invalid
template bounds. The same fixtures run against Windows and the installed Nano shim
in x86 and x64 processes. Plate/wheel heat-exchanger and fan duty-point calculations
are validated by the consuming application's container smoke suite, not by
synthetic shim return values alone.

Rebuild the binaries explicitly before building an image, even if installer binaries
already exist. For example, from the repository root:

```powershell
.\sta-shim\build_shim.ps1
docker build -t ahu-nano-compat:local .\nanoserver-aspnet-x86
```

Use a separate local image tag when validating application changes.

All eight flavours include the native COM STA & Win32 message-queue shim (`nanoserver_sta_shim.dll`). The five WoW64-enabled flavours (`aspnet-x86`, `iis-aspnet-x86`, `iis-aspnet-x64`, `iis-netfx-x86`, `iis-netfx-x64`) also bundle the 32-bit WoW64 subsystem and all eight legacy 32-bit runtimes (`msvbvm60.dll`, VC++ 10.0 / MFC 10.0, `msimg32.dll`, `gdiplus.dll`). The two **`-pure`** IIS flavours omit WoW64 and `wow64_runtimes` for pure 64-bit IIS deployments (~103 MB smaller).

| Folder | Docker Hub Tag (`adaskothebeast/nanoserver`) | Runtime | Web Server & Hosting | Bitness & WoW64 | Measured Size | Port |
| :--- | :--- | :--- | :--- | :--- | ---: | :---: |
| 📁 [`nanoserver-aspnet-x64`](./nanoserver-aspnet-x64) | `:aspnet-x64` | **ASP.NET Core 11.0** (`win-x64`) | **Kestrel** (Self-hosted) | Pure `x64` (no WoW64) | **610 MB** | `8080` |
| 📁 [`nanoserver-aspnet-x86`](./nanoserver-aspnet-x86) | `:aspnet-x86` | **ASP.NET Core 11.0** (`win-x86`) | **Kestrel** (Self-hosted) | `x86` + WoW64 | **706 MB** | `8080` |
| 📁 [`nanoserver-iis-aspnet-x64-pure`](./nanoserver-iis-aspnet-x64-pure) | `:iis-aspnet-x64-pure` | **ASP.NET Core 11.0** (`win-x64`) | **IIS 10** + ANCM V2 (`InProcess` / `OutOfProcess`) | Pure `x64` (no WoW64) | **619 MB** | `80` |
| 📁 [`nanoserver-iis-aspnet-x64`](./nanoserver-iis-aspnet-x64) | `:iis-aspnet-x64` | **ASP.NET Core 11.0** (`win-x64`) | **IIS 10** + ANCM V2 (`InProcess` / `OutOfProcess`) | Hybrid `x64` + WoW64 | **722 MB** | `80` |
| 📁 [`nanoserver-iis-aspnet-x86`](./nanoserver-iis-aspnet-x86) | `:iis-aspnet-x86` | **ASP.NET Core 11.0** (`win-x86`) | **IIS 10** + ANCM V2 (`OutOfProcess`) | `x64` IIS ➡️ `x86` `dotnet.exe` | **715 MB** | `80` |
| 📁 [`nanoserver-iis-netfx-x64-pure`](./nanoserver-iis-netfx-x64-pure) | `:iis-netfx-x64-pure` | **.NET Framework 4.8.1** (`net481`) | **IIS 10** (`System.Web` Integrated) | Pure `x64` `w3wp.exe` (no WoW64) | **625 MB** | `80` |
| 📁 [`nanoserver-iis-netfx-x64`](./nanoserver-iis-netfx-x64) | `:iis-netfx-x64` | **.NET Framework 4.8.1** (`net481`) | **IIS 10** (`System.Web` Integrated) | Hybrid `x64` `w3wp.exe` + WoW64 | **728 MB** | `80` |
| 📁 [`nanoserver-iis-netfx-x86`](./nanoserver-iis-netfx-x86) | `:iis-netfx-x86` | **.NET Framework 4.8.1** (`net481`) | **IIS 10** (`System.Web` Integrated) | `x86` `w3wp.exe` + WoW64 | **727 MB** | `80` |

### Choosing the Right Flavour

```mermaid
flowchart TD
    Start["Select Nano Server Flavour"] --> Host{"Need IIS 10?"}
    Host -- "No (Kestrel)" --> KArch{"32-bit x86 DLLs?"}
    KArch -- "No (Pure x64)" --> AX64["aspnet-x64<br/>610 MB"]
    KArch -- "Yes (x86 / WoW64)" --> AX86["aspnet-x86<br/>706 MB"]

    Host -- "Yes (IIS 10)" --> RT{".NET Runtime?"}
    RT -- "ASP.NET Core 11" --> IAArch{"App / Child Bitness?"}
    IAArch -- "Pure x64 only" --> IAPure["iis-aspnet-x64-pure<br/>619 MB"]
    IAArch -- "x64 + x86 helper" --> IAHyb["iis-aspnet-x64<br/>722 MB"]
    IAArch -- "32-bit x86 app" --> IAX86["iis-aspnet-x86<br/>715 MB"]

    RT -- ".NET Framework 4.8.1" --> NFArch{"App / Child Bitness?"}
    NFArch -- "Pure x64 only" --> NFPure["iis-netfx-x64-pure<br/>625 MB"]
    NFArch -- "x64 + x86 helper" --> NFHyb["iis-netfx-x64<br/>728 MB"]
    NFArch -- "32-bit x86 app" --> NFX86["iis-netfx-x86<br/>727 MB"]
```

---

## 📉 Image Size Optimization Architecture & Measured Results

On top of the bare `mcr.microsoft.com/windows/nanoserver:ltsc2025` base OS (**486 MB**), the `v2.2.1` images previously ranged from **1.11 GB to 1.72 GB** for every WoW64 and IIS flavour. A full container-level audit and multi-stage redesign cut **404 MB to 1,095 MB** per image (**-36.4% to -63.7%**), bringing **every single flavour in the portfolio down to 610 MB – 728 MB** without removing online Windows Updates, IIS security ACLs, COM/STA support, or legacy 32-bit runtime compatibility.

### Measured Size Reduction (`v2.2.1` vs. `v3.0.0`)

| Image (`adaskothebeast/nanoserver`) | `v2.2.1` Size | `v3.0.0` Size | Savings | Reduction | Notes |
| :--- | ---: | ---: | ---: | ---: | :--- |
| `mcr.microsoft.com/windows/nanoserver:ltsc2025` | 486 MB | 486 MB | — | — | Base OS reference |
| `:aspnet-x64` | 613 MB | **610 MB** | -3 MB | -0.5% | Single `.NET 11` zip + merged `RUN` layer |
| `:aspnet-x86` | 1.11 GB (1,110 MB) | **706 MB** | **-404 MB** | **-36.4%** | FoD transplant (WOWSupport) + direct `COPY` |
| `:iis-aspnet-x64` *(hybrid w/ WoW64)* | 1.24 GB (1,240 MB) | **722 MB** | **-518 MB** | **-41.8%** | FoD transplant (IIS + WOWSupport) + merged `RUN` |
| `:iis-aspnet-x64-pure` *(new, no WoW64)* | *(1,240 MB hybrid)* | **619 MB** | **-621 MB** | **-50.1%** | IIS-only FoD transplant; omits WoW64 & `wow64_runtimes` |
| `:iis-aspnet-x86` | 1.23 GB (1,230 MB) | **715 MB** | **-515 MB** | **-41.9%** | FoD transplant (IIS + WOWSupport) + single `.NET 11` zip |
| `:iis-netfx-x64` *(hybrid w/ WoW64)* | 1.72 GB (1,720 MB) | **728 MB** | **-992 MB** | **-57.7%** | FoD transplant + single-bitness `.NET 4.8.1` + symlinks |
| `:iis-netfx-x64-pure` *(new, no WoW64)* | *(1,720 MB hybrid)* | **625 MB** | **-1,095 MB** | **-63.7%** | IIS-only transplant + trimmed x64 `.NET 4.8.1` + symlinks |
| `:iis-netfx-x86` | 1.72 GB (1,720 MB) | **727 MB** | **-993 MB** | **-57.7%** | FoD transplant + trimmed x86 `.NET 4.8.1` + symlinks |

```mermaid
xychart-beta
    title "Image Size Comparison: v2.2.1 Baseline (Bars) vs. v3.0.0 (Line) in MB"
    x-axis ["aspnet-x64", "aspnet-x86", "iis-asp-x64", "iis-asp-pure", "iis-asp-x86", "iis-nfx-x64", "iis-nfx-pure", "iis-nfx-x86"]
    y-axis "Image Size (MB)" 0 --> 1800
    bar [613, 1110, 1240, 1240, 1230, 1720, 1720, 1720]
    line [610, 706, 722, 619, 715, 728, 625, 727]
```

*(Note: For the two new `-pure` flavours, the `v2.2.1` bar shows the corresponding `v2.2.1` hybrid x64 flavour they replace for pure 64-bit workloads.)*

### Root-Cause Audit of `v2.2.1` Bloat

Inspecting the live `v2.2.1` container filesystems and Docker layers revealed four distinct sources of unnecessary disk footprint:

1. **DISM / CBS / `WinSxS` / `SoftwareDistribution` Servicing Overhead (~300–550 MB per FoD image):** Running `DISM /Online /Add-Capability` directly in the final image left behind hundreds of megabytes of `C:\Windows\WinSxS` component manifests and hardlink backups, `SoftwareDistribution\Download` Windows Update caches, `CbsTemp`, and CBS/DISM logs. Diffing a clean `nanoserver:ltsc2025` image against a fully serviced FoD container showed that the **actual runtime file payload** is only **~6.6–7.3 MB** for IIS-only, **~84.1 MB** for WOWSupport, and **~89.8–90.5 MB** for IIS + WOWSupport, plus **357 KB – 2.89 MB** of registry deltas.
2. **Untrimmed Dual-Bitness `.NET Framework 4.8.1` (~475 MB in `iis-netfx-*`):** Copying all of `C:\Windows\Microsoft.NET` from Server Core pulled in both `Framework` (32-bit) and `Framework64` (64-bit), both `GAC_32` and `GAC_64`, `NativeImages` NGEN caches, unused Server Core PowerShell / ServerManager / WPF / tooling directories, duplicate byte-identical DLL copies between `Framework[64]\v4.0.30319` and `assembly\GAC_*`, and leftover `C:\Windows\Temp\iis_*_old` folders from in-container swaps.
3. **Redundant `.NET 11` Runtime Download & Unneeded WoW64 on Pure-x64 IIS Hosts:** `aspnetcore-runtime-11.0.0-win-*.zip` was verified to be a **strict superset** of `dotnet-runtime-11.0.0-win-*.zip` (0 missing files), making the separate `dotnet-runtime` download unnecessary. Meanwhile, pure 64-bit IIS workloads had to carry ~103 MB of `WOWSupport` + `wow64_runtimes` solely because only hybrid x64 IIS images existed.
4. **Windows `RUN` Layer Hive Overhead (~9–10 MB per extra `RUN` step):** Separate `COPY` into `C:\install` + `RUN` move steps (`wow64_runtimes`, `iis_service_monitor.exe`, `mkdir C:\Temp`) each committed a fresh Windows registry/metadata layer delta.

### Multi-Stage Transplant & Trimming Pipeline

```mermaid
flowchart LR
    subgraph S1["Stage 1: fod-builder (DISCARDED)"]
        B1["nanoserver:ltsc2025"] --> B2["fod_transplant snapshot<br/>(FS + Registry baseline)"]
        B2 --> B3["DISM /Online /Add-Capability<br/>(IIS / WOWSupport + Updates)"]
        B3 --> B4["ResolvePendingTransactions<br/>+ stop TrustedInstaller/wuauserv<br/>+ clean CBS/DISM/SoftwareDist"]
        B4 --> B5["fod_transplant export<br/>-> /fod_stage + reg_delta.bin"]
    end

    subgraph S2["Stage 2: netfx-source (iis-netfx only, DISCARDED)"]
        N1["servercore:ltsc2025<br/>(.NET Framework 4.8.1)"] --> N2["trim_netfx.ps1<br/>Single-bitness + drop NativeImages<br/>+ keep 6 compilation DLLs<br/>+ 210 relative NTFS symlinks"]
    end

    subgraph S3["Final Stage: Clean Runtime Image (610 - 728 MB)"]
        F1["Clean nanoserver:ltsc2025<br/>(486 MB, zero WinSxS bloat)"]
        B5 -- "COPY 7 - 90 MB files<br/>+ 0.36 - 2.9 MB reg_delta" --> F1
        N2 -- "COPY 107 - 114 MB<br/>trimmed Microsoft.NET" --> F1
        F1 --> F2["Direct COPY:<br/>wow64_runtimes -> SysWOW64<br/>iis_service_monitor.exe -> C:\"]
        F2 --> F3["Single consolidated RUN:<br/>fod_transplant apply<br/>+ .NET 11 / ANCM / IIS ACLs<br/>+ install_sta_shim + C:\Temp<br/>+ remove C:\install"]
    end
```

### Key Optimization Techniques Implemented

1. **Multi-Stage FoD Transplant with Live Windows Updates (`sta-shim/fod_transplant.cpp`):**
   - Keeps Microsoft's online `DISM /Add-Capability` flow (including live Windows Updates and security patches) inside an intermediate `fod-builder` stage, drains `pending.xml` via `DISM /Online /Get-Capabilities`, stops `TrustedInstaller`/`wuauserv`, and cleans CBS/DISM/SoftwareDistribution caches in-layer.
   - `fod_transplant.exe` (native C++17 with `/guard:cf`) snapshots the clean Nano Server filesystem + `HKLM` hives (`SYSTEM`, `SOFTWARE`) before DISM, exports only added/modified runtime files (excluding `WinSxS`, `servicing`, `Logs`, `SoftwareDistribution`, `CbsTemp`, `Temp`) and a compact binary registry delta (`reg_delta.bin`), and replays the registry delta in the clean final stage.
   - Because `COPY --from=fod-builder` resets NTFS ACLs on newly copied IIS directories, all six IIS Dockerfiles explicitly restore the exact Server/Nano IIS directory ACLs via `icacls` (`C:\inetpub`, `C:\inetpub\temp\apppools`, `C:\Windows\System32\inetsrv\config`, `C:\Windows\System32\inetsrv\config\schema`, `C:\inetpub\wwwroot`, and `C:\inetpub\wwwroot\logs`).
2. **Aggressive Single-Bitness `.NET Framework 4.8.1` Trimming & Relative NTFS Symlinks (`sta-shim/trim_netfx.ps1`):**
   - Retains only the target architecture (`Framework64` + `GAC_64` for x64; `Framework` + `GAC_32` for x86) plus `GAC_MSIL`.
   - Removes `NativeImages` NGEN caches and unused Server Core / PowerShell / ServerManager / WPF / GUI / tooling assemblies, while explicitly preserving the **6 small assemblies required by `System.Web.Compilation`** (`Microsoft.Build.Framework`, `Microsoft.Build.Utilities.v4.0`, `Microsoft.Build.Tasks.v4.0`, `Accessibility`, `System.Data.Services.Design`, `System.Drawing.Design`) so dynamic `.aspx` compilation continues to work out of the box.
   - Deduplicates byte-identical assemblies shared between `Framework[64]\v4.0.30319` and `assembly\GAC_*` using **210 relative NTFS symbolic links** (while keeping `mscorlib.dll` as a real file for CLR startup safety), reclaiming **~62.6 MB** on top of single-bitness trimming. Final `C:\Windows\Microsoft.NET` payload is **107–114 MB** (down from ~475 MB).
   - Eliminates leftover `C:\Windows\Temp\iis_*_old` directories by excluding `inetsrv` from the `fod-builder` transplant in `iis-netfx-*` so Server Core's `.NET`-integrated `inetsrv` copies directly into place.
3. **New Pure-x64 IIS Flavours (`nanoserver-iis-aspnet-x64-pure` & `nanoserver-iis-netfx-x64-pure`):**
   - Preserves `iis-aspnet-x64` and `iis-netfx-x64` as hybrid x64 + WoW64 images for applications that launch 32-bit helper processes, while adding dedicated pure-x64 IIS flavours without `Microsoft.NanoServer.Datacenter.WOWSupport` or `wow64_runtimes` — saving an additional **~103 MB** (**619 MB** and **625 MB**).
4. **Single-Archive `.NET 11` Runtime:**
   - Removes the redundant `dotnet-runtime-11.0.0-win-*.zip` download (since `aspnetcore-runtime-11.0.0-win-*.zip` already contains the complete `Microsoft.NETCore.App` shared framework). Keeps `Microsoft.NETCore.App` diagnostic files intact because `Microsoft.NETCore.App.deps.json` references them.
5. **Direct `COPY` & Single Consolidated `RUN` Layer:**
   - Copies all 8 `wow64_runtimes` DLLs directly into `C:\Windows\SysWOW64\` and `iis_service_monitor.exe` directly into `C:\`, and merges registry replay, runtime setup, IIS/ANCM/ACL configuration, `C:\Temp` creation, STA shim installation, and `C:\install` cleanup into a single `RUN` layer.

### Final Image Layer Breakdown (Measured via `docker history`)

| Flavour | Base OS | FoD Files | `reg_delta` | `wow64_runtimes` | Trimmed `.NET 4.8.1` / `inetsrv` | Consolidated `RUN` (incl. `.NET 11`) | Total |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `:aspnet-x64` | 486 MB | — | — | — | — | 122 MB (+1.4 MB shim) | **610 MB** |
| `:aspnet-x86` | 486 MB | 84.1 MB | 2.79 MB | 13.2 MB | — | 118 MB (+1.4 MB shim) | **706 MB** |
| `:iis-aspnet-x64-pure` | 486 MB | 7.31 MB | 0.36 MB | — | 0.84 MB (ANCM) | 122 MB (+1.6 MB shim/mon) | **619 MB** |
| `:iis-aspnet-x64` | 486 MB | 90.5 MB | 2.89 MB | 13.2 MB | 0.84 MB (ANCM) | 126 MB (+1.6 MB shim/mon) | **722 MB** |
| `:iis-aspnet-x86` | 486 MB | 90.5 MB | 2.89 MB | 13.2 MB | 1.50 MB (ANCM) | 118 MB (+1.6 MB shim/mon) | **715 MB** |
| `:iis-netfx-x64-pure` | 486 MB | 6.59 MB | 0.36 MB | — | 124.7 MB | 5.57 MB (+1.6 MB shim/mon) | **625 MB** |
| `:iis-netfx-x64` | 486 MB | 89.8 MB | 2.89 MB | 13.2 MB | 124.7 MB | 9.60 MB (+1.6 MB shim/mon) | **728 MB** |
| `:iis-netfx-x86` | 486 MB | 89.8 MB | 2.89 MB | 13.2 MB | 123.4 MB | 9.37 MB (+1.6 MB shim/mon) | **727 MB** |

### End-to-End Validation Coverage

All eight optimized images were verified end-to-end on Windows Docker (`desktop-windows`):

- **Build & Tooling Regression:** `sta-shim\build_shim.ps1` (88/88 payload SHA-256 syncs across all 8 flavours), `sta-shim\tests\test_helpers.ps1` (0 failures across installer/monitor/hook regressions), and `sta-shim\tests\test_scripts.ps1` (262/262 checks).
- **COM/STA & Live HTTP Suite (All 8 Flavours):** `NativeShimRegression.exe --require-shim` + all 4 COM/STA toggle modes + live `HealthApi` `GET /health` (`200 {"status":"Healthy"}`) passed on **8/8** images; live dynamic `.aspx` compilation (`System.Web.Compilation`) passed on all **3/3** `iis-netfx-*` flavours (`Is64BitProcess=True` on x64/pure, `False` on x86).
- **IIS Runtime Qualification (All 6 IIS Flavours):** `sta-shim\tests\qualify_iis_runtime.ps1` passed **24/24** checks across all 6 IIS images (default HTTP 200 startup, `W3SVC` stop ➡️ monitor exit 1, and `WAS` host loss ➡️ monitor exit 1).
- **Real-World Downstream Workloads:**
  - **`WkHtmlToX` (`NanoApi` on `:aspnet-x64` Kestrel, 653 MB app image):** Live `/health` (`200 Healthy`), **5/5 sequential** `/pdf` renders in a single native session (`WH_GETMESSAGE` hook path), and **10/10 concurrent** `/pdf` renders — all returning `200` with valid `%PDF-1.4` (5,438+ bytes).
  - **`AdaskoTheBeAsT.YaraX` (`WebApi` on `:aspnet-x64` Kestrel, 661 MB app image, Rust `yara_x_capi.dll`):** Live `/health/live` & `/health/ready` (`200 Healthy`), `/api/v1/yarax/rules` & `/rules/status`, clean + marker matches on `/api/v1/yarax/scan/bytes` and temp-file-spilled `/api/v1/yarax/scan` under `ContainerUser` (`C:\app\temp`), and `/api/v1/diagnostics` (`initialized=2, faulted=0`).
  - **`AhuNew` Standalone Vendor WebApis (`Vendor.ContainerSmoke` on `:aspnet-x86`, 714–786 MB app images):** **32/32 vendors** (**241/241** calculation oracle cases) passed across VB6 (`msvbvm60.dll`), Jet 4.0 OLEDB, MSXML3/4, VC++ 10.0 / ATL / MFC 10.0, Borland Delphi 7 STA COM & native Delphi, 32-bit PowerBASIC TLS, Compaq Visual Fortran, SQLite, native C++ DLL/EXE, and managed ports.
  - **`AhuNew` Multi-Vendor IIS Host (all 32 IIS AppPools on `:iis-aspnet-x86`, 1.42 GB combined image):** Built cleanly with `ApplicationPoolIdentity` + `loadUserProfile:true` + OutOfProcess ANCM v2; **32/32 hosted IIS sub-applications** (**241/241** oracle calculations) passed live against the running container.

---

## 🏗️ Three-Part Architecture: Base Host, Sample App & Self-Contained COM/STA Test Suite

Every folder is cleanly separated into three parts:

1. 🧱 **Part 1 — Reusable Base Host Container (`<folder>\Dockerfile`)**
   - Built once and pushed to Docker Hub (`adaskothebeast/nanoserver:<flavour>`).
   - Uses `.dockerignore` to ignore `HealthApi\` and `Tests\` so application or test changes never trigger a base image rebuild.
2. 🚀 **Part 2 — Sample `HealthApi` Container (`<folder>\HealthApi\Dockerfile`)**
   - Compiles `HealthApi.csproj` using `mcr.microsoft.com/dotnet/sdk:11.0-windowsservercore-ltsc2025` as a multi-stage build step.
   - Layers the published output onto the exact `v3.0.2` base tag for that flavour.
   - Serves `GET /health` ➡️ `200 OK` `{"status":"Healthy"}`.
3. 🧪 **Part 3 — Self-Contained COM & STA Test Suite (`<folder>\Tests\Dockerfile`)**
   - Contains C++ ATL COM server source (`Tests\src\NativeCOM\`), native lifetime-probe source (`Tests\src\NativeLifetimeProbe\`), prebuilt fixtures (`Tests\native\`), and the managed suite (`Tests\AdaskoTheBeAsT.Interop.COM.Test\`). The managed library is the `AdaskoTheBeAsT.Interop.COM` 5.1.0 NuGet package, not source in `Tests\src`.
   - Runs `NativeShimRegression.exe --require-shim` in a fresh process before the managed modes. Its shared source is `sta-shim\tests\native_regression.cpp`; normal `user32.dll` imports avoid managed interception and report final call targets.
   - Runs the suite on the same exact base tag across all 4 STA shim toggle modes (`Default`, `OS-Level STA Shim Only`, `Library In-Process STA Shim Only`, and `Both Disabled + Runtime Toggle`).

Both Dockerfiles accept `--build-arg BASE_IMAGE=<image>` to test a locally
built candidate instead of the published base. The base-image Dockerfiles still
build from Microsoft's Nano Server image.

> **Generated binaries:** The per-flavour `sta-shim\` staging directories and all `.exe` files are excluded from Git. Root `.\go.ps1` runs `.\sta-shim\build_shim.ps1` to compile and stage the runtime binaries and native test fixtures, including `NativeShimRegression.exe`.
> Bitdefender may flag `NativeShimRegression*.exe`, which is built from [`sta-shim\tests\native_regression.cpp`](./sta-shim/tests/native_regression.cpp). If it is flagged during a test build, review the detection and report a suspected false positive to the vendor.

---

## 🛠️ Build, Run & Push Scripts

Each flavour uses the same simple PowerShell (`.ps1`) scripts:

### 1️⃣ Base Host Container (run from `<folder>\` or root `.\go.ps1` / `.\push.ps1`)

- 🔨 **`go.ps1`** — Build the reusable base host image (running root `.\go.ps1` first builds the shim, `fod_transplant.exe`, and native test fixtures, then builds all 8 flavours). These images require a Windows Docker engine. If Docker Desktop has a `desktop-windows` context, select it for the current PowerShell session with `$env:DOCKER_CONTEXT = 'desktop-windows'`.

  ```powershell
  docker build --pull -t adaskothebeast/nanoserver:<flavour> .
  ```

- ▶️ **`run.ps1`** — Run the base host container interactively on port `8080`:

  ```powershell
  docker run --rm -it -p 8080:80 adaskothebeast/nanoserver:<flavour>
  ```

  *(Uses `-p 8080:8080` for `nanoserver-aspnet-x86` and `nanoserver-aspnet-x64`.)*
- ☁️ **`push.ps1`** — Tag and push all version tags to Docker Hub (`adaskothebeast/nanoserver`).

### 2️⃣ Sample `HealthApi` Container (run from `<folder>\HealthApi\`)

- 🔨 **`HealthApi\go.ps1`** — Build the sample `HealthApi` container on top of the base image:

  ```powershell
  docker build -t adaskothebeast/nanoserver:<flavour>-sample .
  ```

- ▶️ **`HealthApi\run.ps1`** — Run the sample `HealthApi` container on port `8080`:

  ```powershell
  docker run --rm -it -p 8080:80 adaskothebeast/nanoserver:<flavour>-sample
  ```

- ✅ **Verify the health check endpoint:**

  ```powershell
  curl.exe -i --fail http://localhost:8080/health
  # HTTP/1.1 200 OK
  # {"status":"Healthy"}
  ```

### 3️⃣ COM & STA Interop Test Container (run from `<folder>\Tests\` or root `.\test.ps1`)

If you haven't run root `.\go.ps1`, run `.\sta-shim\build_shim.ps1` from the repository root to build and stage the native test fixtures.

- 🔨 **`Tests\go.ps1`** — Build the COM & STA test container on top of the base image:

  ```powershell
  docker build -t adaskothebeast/nanoserver:<flavour>-tests .
  ```

- ▶️ **`Tests\run.ps1`** — Run the full test suite across all 4 STA shim toggle modes inside the container:

  ```powershell
  docker run --rm adaskothebeast/nanoserver:<flavour>-tests
  ```

---

## 🐳 Docker Hub Tags (`adaskothebeast/nanoserver`)

Each `push.ps1` tags and pushes a floating flavour tag plus exact, minor, and major version tags with the container revision suffix (`-v3.0.2`, `-v3.0`, `-v3`). The examples below show what the scripts are configured to push, not which tags are already published.

To bump the 3-tier version tags (`x.x.x`, `x.x`, and `x`) across all 8 subfolder `push.ps1` files at once, run **`set-version.ps1`**:

```powershell
# Updates all 8 push.ps1 files (both tag and push lines) to -v3.0.2, -v3.0, and -v3
.\set-version.ps1 -Version 3.0.2

# Optional: also set the .NET runtime version in Dockerfiles & push.ps1 files
.\set-version.ps1 -Version 3.0.2 -DotNetVersion 11.0.1
```

- **ASP.NET Core 11 (`x86` Kestrel):**
  - `adaskothebeast/nanoserver:aspnet-x86`
  - `adaskothebeast/nanoserver:aspnet-x86-11.0.1-ltsc2025-v3.0.2`
  - `adaskothebeast/nanoserver:aspnet-x86-11.0-ltsc2025-v3.0`
  - `adaskothebeast/nanoserver:aspnet-x86-11-ltsc2025-v3`
- **ASP.NET Core 11 (`x64` Kestrel):**
  - `adaskothebeast/nanoserver:aspnet-x64`
  - `adaskothebeast/nanoserver:aspnet-x64-11.0.1-ltsc2025-v3.0.2`
  - `adaskothebeast/nanoserver:aspnet-x64-11.0-ltsc2025-v3.0`
  - `adaskothebeast/nanoserver:aspnet-x64-11-ltsc2025-v3`
- **IIS 10 + ASP.NET Core 11 (`x86` OutOfProcess):**
  - `adaskothebeast/nanoserver:iis-aspnet-x86`
  - `adaskothebeast/nanoserver:iis-aspnet-x86-11.0.1-ltsc2025-v3.0.2`
  - `adaskothebeast/nanoserver:iis-aspnet-x86-11.0-ltsc2025-v3.0`
  - `adaskothebeast/nanoserver:iis-aspnet-x86-11-ltsc2025-v3`
- **IIS 10 + ASP.NET Core 11 (`x64` Hybrid w/ WoW64, InProcess / OutOfProcess):**
  - `adaskothebeast/nanoserver:iis-aspnet-x64`
  - `adaskothebeast/nanoserver:iis-aspnet-x64-11.0.1-ltsc2025-v3.0.2`
  - `adaskothebeast/nanoserver:iis-aspnet-x64-11.0-ltsc2025-v3.0`
  - `adaskothebeast/nanoserver:iis-aspnet-x64-11-ltsc2025-v3`
- **IIS 10 + ASP.NET Core 11 (`x64` Pure, no WoW64, InProcess / OutOfProcess):**
  - `adaskothebeast/nanoserver:iis-aspnet-x64-pure`
  - `adaskothebeast/nanoserver:iis-aspnet-x64-pure-11.0.1-ltsc2025-v3.0.2`
  - `adaskothebeast/nanoserver:iis-aspnet-x64-pure-11.0-ltsc2025-v3.0`
  - `adaskothebeast/nanoserver:iis-aspnet-x64-pure-11-ltsc2025-v3`
- **IIS 10 + .NET Framework 4.8.1 (`x86`):**
  - `adaskothebeast/nanoserver:iis-netfx-x86`
  - `adaskothebeast/nanoserver:iis-netfx-x86-4.8.1-ltsc2025-v3.0.2`
  - `adaskothebeast/nanoserver:iis-netfx-x86-4.8-ltsc2025-v3.0`
  - `adaskothebeast/nanoserver:iis-netfx-x86-4-ltsc2025-v3`
- **IIS 10 + .NET Framework 4.8.1 (`x64` Hybrid w/ WoW64):**
  - `adaskothebeast/nanoserver:iis-netfx-x64`
  - `adaskothebeast/nanoserver:iis-netfx-x64-4.8.1-ltsc2025-v3.0.2`
  - `adaskothebeast/nanoserver:iis-netfx-x64-4.8-ltsc2025-v3.0`
  - `adaskothebeast/nanoserver:iis-netfx-x64-4-ltsc2025-v3`
- **IIS 10 + .NET Framework 4.8.1 (`x64` Pure, no WoW64):**
  - `adaskothebeast/nanoserver:iis-netfx-x64-pure`
  - `adaskothebeast/nanoserver:iis-netfx-x64-pure-4.8.1-ltsc2025-v3.0.2`
  - `adaskothebeast/nanoserver:iis-netfx-x64-pure-4.8-ltsc2025-v3.0`
  - `adaskothebeast/nanoserver:iis-netfx-x64-pure-4-ltsc2025-v3`

---

## What's New in `v3.0.2`

**December 2026 out-of-band security rebuild addressing Microsoft's December 10, 2026 Windows Server 2025 update (`KB5143580`, OS Build `10.0.26100.34034`) for the critical actively exploited IIS vulnerability `CVE-2026-105519`.**

- **Critical IIS Security Fix — [CVE-2026-105519](https://msrc.microsoft.com/update-guide/vulnerability/CVE-2026-105519) (CVSS 8.1, actively exploited) & Windows Server 2025 OOB Base OS Update ([`KB5143580`](https://support.microsoft.com/en-us/servicing/os/windows-server/2026/12/kb5143580-windows-server-2025-security-update), OS Build `10.0.26100.34034`):**
  - Addresses an unauthenticated IIS path/query desynchronization vulnerability that can bypass application access restrictions (ASP.NET Forms authentication or URL-based authorization), leak sensitive data, cause denial of service, or lead to remote code execution ([MSRC customer guidance](https://www.microsoft.com/en-us/msrc/blog/2026/12/customer-guidance-for-the-out-of-band-iis-security-update-cve-2026-105519)).
  - Separate from the December 8 `.NET Framework` update (`KB5137282` / `CVE-2026-142748`); both updates are included in `v3.0.2`.
  - All 8 flavours are rebuilt via `--pull` onto the `10.0.26100.34034` MCR base images (`mcr.microsoft.com/windows/nanoserver:ltsc2025` / `ltsc2025-KB5143580`, `mcr.microsoft.com/dotnet/framework/runtime:4.8.1-windowsservercore-ltsc2025`, and `mcr.microsoft.com/dotnet/sdk:11.0-windowsservercore-ltsc2025`).
- **Tag & version updates:** Bumped all 8 flavour `push.ps1` scripts, `HealthApi`/`Tests` `BASE_IMAGE` defaults, and `sta-shim/tests/test_scripts.ps1` assertions to `v3.0.2`. Bundled `.NET 11.0.1` / `ASP.NET Core 11.0.1` and `.NET Framework 4.8.1` versions are unchanged.

## What's New in `v3.0.1`

**December 2026 emergency security rebuild addressing Microsoft's December 8, 2026 security updates — including the critical actively exploited IIS / ASP.NET Framework RCE ("NemesIIS"), the `HTTP.sys` `web.config` leak ("iis2bleed"), the Windows Server 2025 December 2026 base OS update, and `.NET 11.0.1` / `ASP.NET Core 11.0.1`.**

Because Windows containers do not support in-place Windows Update patching from the host, **all 8 base container images and downstream application images must be rebuilt and redeployed** onto `v3.0.1`.

- **Critical `.NET Framework` / IIS RCE — [CVE-2026-142748 ("NemesIIS")](https://msrc.microsoft.com/update-guide/vulnerability/CVE-2026-142748) (CVSS 9.8, CWE-94):**
  - Unauthenticated, single-request code injection in classic ASP.NET's dynamic compilation pipeline on IIS (`.NET Framework 3.5` and `4.6.2`–`4.8.1`, Windows Server 2012–2025). Public PoCs and active in-the-wild exploitation were reported within hours of disclosure on December 9, 2026 ([CERT-EU Advisory 2026-024](https://cert.europa.eu/publications/security-advisories/2026-024/)). ASP.NET Core is not affected.
  - Fixed on Windows Server 2025 by the [December 8, 2026 `.NET Framework` Cumulative Update (`KB5137282`)](https://learn.microsoft.com/en-us/dotnet/framework/release-notes/2026/12-08-december-cumulative-update), which updates `System.Web.dll` to `4.8.9366.0`.
  - **Dockerfile fix for `iis-netfx-*`:** Bare `mcr.microsoft.com/windows/servercore:ltsc2025` (and `mcr.microsoft.com/dotnet/sdk:11.0-windowsservercore-ltsc2025`) does **not** include `.NET Framework` cumulative updates. All three `.NET Framework 4.8.1` IIS Dockerfiles (`nanoserver-iis-netfx-x64`, `nanoserver-iis-netfx-x64-pure`, and `nanoserver-iis-netfx-x86`) now switch their `installer` stage to `mcr.microsoft.com/dotnet/framework/runtime:4.8.1-windowsservercore-ltsc2025` (currently `4.8.1-20261208-windowsservercore-ltsc2025` with `KB5137282` pre-applied) so both `KB5137282` and future monthly `.NET Framework` patches are harvested automatically.
- **High-Severity `HTTP.sys` Out-of-Bounds Read — [CVE-2026-145705 ("iis2bleed")](https://msrc.microsoft.com/update-guide/vulnerability/CVE-2026-145705) (CVSS 7.5) & Windows Server 2025 Base OS Update (`KB5134635`, OS Build `10.0.26100.34029`):**
  - Fixes an unauthenticated `HTTP.sys` HTTP/2 and HTTP/3 range-request out-of-bounds read that can leak cached files (such as `web.config`, including explicit `machineKey` secrets) or crash the host, along with the full December 8, 2026 Windows Server 2025 cumulative security update (`KB5134635`, shipped in [Windows Server containers for December 2026 (`KB5136600`)](https://support.microsoft.com/en-us/servicing/os/server-containers/2026/12/windows-server-container-for-december-2026)).
  - All 8 base-image `go.ps1` scripts now pass `docker build --pull` so rebuilds always pull fresh `mcr.microsoft.com/windows/nanoserver:ltsc2025` (`ltsc2025-KB5134635`) and builder images instead of reusing cached layers.
- **`.NET 11.0.1` & `ASP.NET Core 11.0.1` ([December 8, 2026 Servicing Update](https://devblogs.microsoft.com/dotnet/dotnet-and-dotnet-framework-december-2026-servicing-updates/)):**
  - Updated all 5 ASP.NET Core flavours (`aspnet-x64`, `aspnet-x86`, `iis-aspnet-x64`, `iis-aspnet-x64-pure`, and `iis-aspnet-x86`) from `11.0.0` to **`11.0.1`** (both the ASP.NET Core runtime and ANCM V2 `aspnetcoremodule_x64_en_v2_11.0.1.msi`), addressing **26 CVEs** across `.NET 11` and `ASP.NET Core 11` — including remote code execution vulnerabilities ([CVE-2026-133293](https://msrc.microsoft.com/update-guide/vulnerability/CVE-2026-133293), Microsoft QUIC [CVE-2026-135352](https://msrc.microsoft.com/update-guide/vulnerability/CVE-2026-135352) CVSS 9.8, and [CVE-2026-139922](https://msrc.microsoft.com/update-guide/vulnerability/CVE-2026-139922)), ASP.NET Core Elevation of Privilege ([CVE-2026-133290](https://msrc.microsoft.com/update-guide/vulnerability/CVE-2026-133290)), information disclosures, security feature bypasses, and denial-of-service fixes.
  - Downstream apps referencing out-of-band NuGet packages `Microsoft.AspNetCore.Grpc.JsonTranscoding` (`CVE-2026-133295`), `System.Security.Cryptography.Cose` (`CVE-2026-133286`), or `System.Net.Http.WinHttpHandler` (`CVE-2026-133287`) should also update those packages to `11.0.1` and rebuild.
- **Tag & build updates:** Bumped all 8 flavour `push.ps1` scripts, `HealthApi`/`Tests` `BASE_IMAGE` defaults, and `sta-shim/tests/test_scripts.ps1` assertions to `v3.0.1` (`11.0.1` for ASP.NET Core; `4.8.1` for `.NET Framework`). If internet-facing `.NET Framework` IIS containers were exposed prior to patching, review logs for signs of compromise and rotate any explicit `machineKey` or application secrets.

## What's New in `v3.0.0`

**Major image size optimization across the entire Nano Server 2025 portfolio (404 MB – 1,095 MB saved per image, -36.4% to -63.7%) plus two new pure-x64 IIS flavours.** Every flavour now fits between **610 MB and 728 MB** while keeping online Windows Updates, IIS security ACLs, COM/STA support, live `.aspx` compilation, and full 32-bit compatibility intact.

- **Multi-stage FoD file + registry delta transplant (`fod_transplant.exe`):** Installs `Microsoft.NanoServer.IIS` and/or `WOWSupport` with online Windows Updates in a disposable `fod-builder` stage, finishes CBS servicing, cleans servicing caches, and transplants only the minimal runtime files + `HKLM` registry delta into a clean `nanoserver:ltsc2025` final stage (saving ~300–550 MB of `WinSxS`/`SoftwareDistribution` overhead per image).
- **Aggressive single-bitness `.NET Framework 4.8.1` trimming + NTFS symlink deduplication:** Trims `C:\Windows\Microsoft.NET` from ~475 MB down to **107–114 MB** by keeping only the target architecture (`Framework` + `GAC_32` for x86; `Framework64` + `GAC_64` for x64) plus `GAC_MSIL`, preserving the 6 MSBuild/Design assemblies required by `System.Web.Compilation`, and deduplicating 210 identical `Framework`/`GAC` DLLs via relative NTFS symlinks (saving 62.6 MB while keeping `mscorlib.dll` real).
- **Two new pure-x64 IIS flavours (`:iis-aspnet-x64-pure` at 619 MB and `:iis-netfx-x64-pure` at 625 MB):** Drop `WOWSupport` and `wow64_runtimes` (~103 MB) for pure 64-bit IIS workloads, while keeping `:iis-aspnet-x64` (722 MB) and `:iis-netfx-x64` (728 MB) as hybrid x64 images with WoW64.
- **Single-archive `.NET 11` runtime & layer consolidation:** Removed the redundant `dotnet-runtime` zip download (`aspnetcore-runtime-11.0.0` is a strict superset) and collapsed setup into a single `RUN` layer across all 8 Dockerfiles.
- **Full qualification:** 8/8 base images passed `NativeShimRegression`, 4-mode COM/STA tests, and `HealthApi`; 3/3 `.NET Framework` images passed live dynamic `.aspx` compilation; 6/6 IIS images passed `qualify_iis_runtime.ps1` (24/24 checks); and downstream validation passed 100% across `WkHtmlToX` (`:aspnet-x64`), `AdaskoTheBeAsT.YaraX` (`:aspnet-x64`), and all **32/32** `AhuNew` legacy vendor engines (241/241 oracle cases both standalone on `:aspnet-x86` and combined in IIS on `:iis-aspnet-x86`). See [Image Size Optimization Architecture & Measured Results](#-image-size-optimization-architecture--measured-results) for full tables and diagrams.

## What's New in `v2.2.1`

**wkhtmltox 0.12.6 x64 no longer hangs on the second PDF conversion in the same
native session.** The shim now invokes thread-local `WH_GETMESSAGE` hooks from
`PeekMessage` and `GetMessage`, allowing Qt to keep delivering queued events.
The [headless font and app-local spooler setup below](#wkhtmltox-pdf-rendering-on-nano-server)
still applies. Per-PDF session recycling is no longer needed to avoid this hang.

Native hook regressions passed on x64 and x86 under WoW64. On x64, the unchanged
wkhtmltox binary rendered five PDFs in one native session, and NanoApi served
100 PDF requests with 10 client threads and session recycling disabled.
The bundled .NET versions are unchanged.

## What's New in `v2.1.0`

### wkhtmltox PDF rendering on Nano Server

The native shim can run **wkhtmltox 0.12.6 x64** directly on Nano Server 2025
for headless HTML-to-PDF conversion. The shim adds the missing GDI exports
`GetCharABCWidthsFloatW` and `ResetDCW` and provides opt-in font enumeration,
metrics, TrueType tables, and glyph outlines.

1. Use a Nano image with the headless font shim (`2.1.0` or later) and set
   `NANOSERVER_ENABLE_HEADLESS_FONTS=1` before starting the process.
2. Put an app-local `winspool.drv` beside `wkhtmltox.dll` for `EnumFormsW`.
   The copy from `mcr.microsoft.com/dotnet/sdk:11.0-windowsservercore-ltsc2025`
   was verified for PDF conversion and can be copied from the SDK build stage:

   ```dockerfile
   COPY --from=build ["C:/Windows/System32/winspool.drv", "C:/app/winspool.drv"]
   ```

   This assumes the published `wkhtmltox.dll` is in `C:\app`. Leave Nano's
   `comdlg32.dll` and `imm32.dll` forwarders in place.
3. Use the built-in Lucida Console or install licensed static TrueType
   (`.ttf`) faces in `C:\Windows\Fonts`. Register each additional face under
   `HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Fonts` before startup.
   Select the family, weight, and style in CSS. The shim matches the nearest
   installed style and defaults to Lucida Console when present if the requested
   family is unavailable.

On Nano Server 2025 x64, the direct rendering probe produced visible,
extractable Unicode text and embedded Arial Regular, Bold, Italic, and Times
New Roman in one PDF. Font API regressions also passed on x86 under WoW64.
This is scoped PDF support, not full Server Core rendering parity or physical
printing support. Per-user fonts, web fonts, font collections, variable fonts,
and CFF outlines are not supported.

## What's New in `v2.0.0`

Container revision **`2.0.0`** moves the four x86 and x64 Kestrel and IIS
ASP.NET Core flavours to **.NET and ASP.NET Core `11.0.0`**. The ASP.NET Core
`HealthApi` samples now target `net11.0`; the two classic IIS flavours and
their samples stay on **.NET Framework `4.8.1`**. Use images from the `1.8.0`
line if your application still needs the bundled .NET 10 runtime.

- All six managed test projects use `AdaskoTheBeAsT.Interop.COM` `5.0.0`.
  They add `net11.0`, retain `net10.0` and .NET Framework 4.7.2, 4.8, and
  4.8.1 targets, and drop `net8.0` and `net9.0`. New fallback tests check
  that COM initialization matches the calling thread's apartment and is
  balanced by uninitialization.
- The native STA shim accepts the queue masks containing `QS_TRANSFER` that
  `CoWaitForMultipleHandles` uses. Native regression tests check that an STA
  can process the final release of a COM object marshaled to another thread,
  both when the release is queued before the wait and when it arrives during it.

## What's New in `v1.8.0`

Container revision **`1.8.0`** keeps ASP.NET Core on **`10.0.15`** and the
classic IIS images on **.NET Framework `4.8.1`**. It helps legacy components
initialize and run headlessly with more OLE and Win32 support, a writable
`C:\Temp`, and safer installer updates. See the
[full `1.8.0` changelog](./CHANGELOG.md#180---2026-11-15) for the complete list.

Native compatibility changes include:

- An `olepro32.dll` forwarder with Windows-compatible names and ordinals.
  Property-frame UI returns `E_NOTIMPL`; it does not display or simulate a UI.
- Bounded ANSI `GetTextExtentExPointA` using fixed 8-by-16 font cells, with
  negative-count and width-overflow checks. This is not font shaping:
  `GetCharacterPlacementA/W` and `GetGlyphOutlineA/W` remain unsupported on
  Nano, even where an export is present.
- A process-local atom fallback when the native global table is inaccessible.
  Routing happens inside the loaded atom provider, including for subsequent
  client `DllMain` calls. The provider is fixed for the process; this is not a
  cross-process atom service, and kernel32 KnownDLL settings are unchanged.
- Balanced legacy OLE initialization, stream persistence, runnable-object
  helpers, and native data-advise holders with owned sink references.
- Promoted `shlwapi.dll` forwarders, Unicode string helpers, and classic Unicode
  wrapper ordinals. `StrNCatW` counts the appended segment, including its NUL,
  rather than the total destination-buffer capacity.
- Listable, writable `C:\Temp` as `TEMP` and `TMP` in all six Dockerfiles, with
  SID-based grants retaining users and IIS service identities.
- A native nontransactional dispenser manager, `comsvcs.dll` and `mtxdm.dll`
  entry points. Resources are destroyed after reset rather than cached.
  COM+ transactions and cross-object resource pooling are not implemented.
  The provider pins its code before registering callbacks. Restoring original
  hooks does not unload callback code or native COM vtables.
- Honest dynamic SxS feature detection: when Nano's `FindActCtxSectionStringW`
  reports an unsupported API, dynamic lookup reports it as unavailable. This
  allows legacy runtimes to use their existing non-SxS fallback, without
  modifying runtime binaries or manufacturing assembly identities.

`NanoServerStaShim_GetCapabilities(1)` returns an additive capability bitmask:
`0x01` ANSI text extent, `0x02` Unicode string helpers, `0x04` legacy OLE,
`0x08` nontransactional dispenser, `0x10` atom-provider routing, and `0x20`
unavailable-SxS feature-probe routing. Unknown
query versions and disabled providers return zero. An image tag or an exported
stub alone is not a capability check.

The installer prepares import and export changes in memory, then commits each
rewritten DLL once through verified staging and rollback. Byte-identical
reinstalls do not replace it. Backup cleanup uses POSIX unlink semantics; after
`STATUS_CANNOT_DELETE`, a guarded POSIX replacement can remove the backup name
with an owned delete-on-close marker. This does not truncate an existing image
stream, ignore read-only attributes, or force an image-section check. Any
remaining cleanup failure fails installation.

The native regressions exercise public imports, persistence failures, advise
ownership and reentrancy, classic ordinal mappings, resource lifetime, and
late-loaded atom calls from `DllMain`. A kernel32-only child releases its last
explicit provider handle, loads another companion, and verifies a clean process
exit. The separately built `MappedInstallerRegression_x86.exe` and
`MappedInstallerRegression_x64.exe` hold all eight rewritten forwarders across
two installer passes and process teardown. Run these installer probes only as
administrator in disposable Nano containers, never on the workstation.
All six four-mode test runs pass, but full `1.8.0` qualification remains blocked
by two early x86 `STATUS_CONFLICTING_ADDRESSES` exits on the `iis-aspnet-x64`
candidate. Later clean diagnostic runs do not clear those failures. Exact
results and remaining gates are recorded in
[`docs/plan-2026-11-14.md`](./docs/plan-2026-11-14.md).
An unmodified x86 VC90 CRT and C++ runtime pass a real loading/allocation/math
probe, including real C++ execution, with their adjacent private manifest. Nano still does not create or
activate that manifest: this is non-SxS loading, not assembly-identity isolation.
VC80 and x64 VC90 loading are not qualified. Functional Windows SxS lookups are
left unchanged. The shim never fabricates successful activation-context results.

## What's New in `v1.7.0`

Container revision **`1.7.0`** adds legacy file reads, message waits, registered
messages, and headless region/palette/bitmap compatibility. MFC startup can use its
existing unsupported-SxS fallback and attach windows through current-thread CBT
creation hooks. Standard and extended modeless dialog templates support child
creation, initialization, message results, and cleanup without a desktop renderer.

Native regression fixtures cover ANSI/Unicode entry points and both pointer widths
against Windows and the installed Nano shim. Full activation-context emulation,
modal dialog loops, and interactive controls remain out of scope. See
[`CHANGELOG.md`](./CHANGELOG.md) for the complete release notes.

## ✨ What's New in `v1.6.0`

Container revision **`1.6.0`** adds end-to-end support for **32-bit Embarcadero / Borland Delphi VCL (`System.Classes`, `Vcl.Forms`, `Vcl.Controls`, `Vcl.Graphics`, `Winapi.FlatSB`, `Winapi.MMSystem`) calculation libraries**, **headless primary monitor enumeration**, and **per-monitor 96-DPI scaling** on Windows Nano Server 2025 (see [`CHANGELOG.md`](./CHANGELOG.md) and [Breakthrough #6 below](#8-breakthrough-6-running-legacy-32-bit-embarcadero--borland-delphi-vcl-calculation-dlls-flatsb-headless-primary-monitor--per-monitor-dpi)):

- **Added — 22 Delphi VCL Forwarder Exports (`gdi32.dll`, `user32.dll`, `ole32.dll`, `comctl32.dll`, `winmm.dll`):**
  - **`gdi32.dll` (4 added, 74 total shimmed forwarder exports):** `CopyEnhMetaFileW`, `GetEnhMetaFileDescriptionA`, `GetEnhMetaFileDescriptionW`, and `GetTextCharacterExtra`.
  - **`user32.dll` (3 added, 27 total shimmed forwarder exports):** `LoadCursorFromFileA`, `LoadCursorFromFileW`, and `SetGestureConfig`.
  - **`ole32.dll` (1 added, 6 total shimmed forwarder exports):** `IsEqualGUID`.
  - **`comctl32.dll` (12 added Flat Scroll Bar exports, 14 total shimmed forwarder exports):** `InitializeFlatSB`, `UninitializeFlatSB`, `FlatSB_EnableScrollBar`, `FlatSB_ShowScrollBar`, `FlatSB_GetScrollRange`, `FlatSB_GetScrollInfo`, `FlatSB_GetScrollPos`, `FlatSB_GetScrollProp`, `FlatSB_SetScrollPos`, `FlatSB_SetScrollInfo`, `FlatSB_SetScrollRange`, and `FlatSB_SetScrollProp`.
  - **`winmm.dll` (2 added exports, 3 total patched forwarder exports):** `sndPlaySoundA` and `sndPlaySoundW` alongside `PlaySoundA`.
- **Added — 11 Headless Primary Monitor & Per-Monitor 96-DPI Shims (`TScreen` & `TCustomForm` Compatibility):**
  - Even headless Delphi DLLs that link `Vcl.Forms` / `Vcl.Controls` enumerate display monitors (`EnumDisplayMonitors`, `MonitorFromWindow`, `MonitorFromPoint`, `MonitorFromRect`, `GetMonitorInfoW`, `GetMonitorInfoA`) and query per-monitor DPI (`SHCore!GetDpiForMonitor`, `GetDpiForMonitorInternal`, `user32!GetSystemMetricsForDpi`, `GetDpiForSystem`, `GetDpiForWindow`).
  - On stock Nano Server, `EnumDisplayMonitors` returns `0` monitors and `GetDpiForMonitor` returns `0` DPI, causing `TCustomForm` initialization (`ReadState` / `ScaleForPPI`) to crash with hardware exception `0xC0000094` (`STATUS_INTEGER_DIVIDE_BY_ZERO`, `idiv ecx` where `FCurrentPPI == 0`).
  - `nanoserver_sta_shim.dll` now provides a synthetic `1024x768` primary monitor (`HMONITOR = 0x00010001`, work area `1024x746`, device `"\\.\DISPLAY1"`, `MONITORINFOF_PRIMARY`) and returns `96x96` DPI across all 11 monitor/DPI APIs (33 new exports in `nanoserver_sta_shim.dll` in total).
- **Modified / Changed — `SHCore.dll` Delay-Load Hooking & `winmm.dll` Forwarder Patching:**
  - Extended `nanoserver_sta_shim.dll` (`RefreshHooksLocked`, `OnDllNotification`, and `NanoServerStaShim_RestoreOriginal`) to discover and hook `shcore.dll` delay-load tables (`ext-ms-win-rtcore-ntuser-dpi-l1-1-0.dll` and `ext-ms-win-rtcore-ntuser-sysparams-l1-1-0.dll`) when `SHCore.dll` is loaded.
  - Extended `install_sta_shim.exe` (`PreflightArchitecture`, `InstallArchitecture`, and `RequiredExports`) to preflight, patch, and verify `winmm.dll` in `System32\forwarders` and `SysWOW64\forwarders` and copy the patched forwarder to `System32\winmm.dll` and `SysWOW64\winmm.dll`.
  - Added native regression checks (`Delphi_headless_monitor_enumeration_and_info`, `Delphi_vcl_exports_and_dpi_on_shim`) in `sta-shim/tests/native_regression.cpp` and installer PE verification checks (`R02_verified_PE32_comctl32_exports`, `R02_verified_PE32_winmm_exports`) in `sta-shim/tests/installer_regression.cpp`.

---

## ✨ What's New in `v1.5.0`

Container revision **`1.5.0`** adds end-to-end support for **legacy 32-bit Visual C++ 10.0 / MFC 10.0 (`mfc100u.dll` / `mfc100.dll` / `atl100.dll`) and GDI+ (`gdiplus.dll`) calculation libraries** plus **broken PE forwarder redirection in `shell32.dll`** on Windows Nano Server 2025 (see [`CHANGELOG.md`](./CHANGELOG.md) and [Breakthrough #5 below](#7-breakthrough-5-running-legacy-32-bit-visual-c-100--mfc-mfc100udll--gdi-gdiplusdll-calculation-libraries--redirecting-broken-shell32dll-forwarders)):

- **Build-Time Provisioned 32-Bit Visual C++ 10.0 / MFC 10.0, GDI+ & Imaging Runtimes (`SysWOW64`):** The five WoW64-enabled Dockerfiles (`aspnet-x86`, `iis-aspnet-x64`, `iis-aspnet-x86`, `iis-netfx-x64`, `iis-netfx-x86`) download and extract `msvbvm60.dll` (`6.00.9848` from Microsoft's symbol server), the official Microsoft Visual C++ 2010 SP1 MFC Security Update redistributable (`KB2565063` / `vcredist_x86.exe` $\rightarrow$ `msvcr100.dll`, `msvcp100.dll`, `atl100.dll`, `mfc100.dll`, `mfc100u.dll`), and Server Core's `msimg32.dll` and `WinSxS` `gdiplus.dll` in their `windowsservercore-ltsc2025` `installer` build stage (`C:\wow64_runtimes\`), then preflight and install all 8 DLLs into `C:\Windows\SysWOW64` via `install_sta_shim.exe --require-wow64`—keeping third-party/Microsoft redistributable binaries out of the Git repository.
- **46 Additional Static & Delay-Loaded Shim Exports (`gdi32.dll`, `user32.dll`, `shell32.dll`, `winspool.drv`, `winmm.dll`):**
  - **`gdi32.dll` (40 exports):** `AbortPath`, `AngleArc`, `ArcTo`, `Chord`, `CombineTransform`, `CopyMetaFileW`, `CreateEllipticRgn`, `DrawEscape`, `EnumEnhMetaFile`, `ExtFloodFill`, `FlattenPath`, `FrameRgn`, `GdiComment`, `GetArcDirection`, `GetBoundsRect`, `GetDCDpiScaleValue`, `GetGraphicsMode`, `GetMiterLimit`, `GetPath`, `GetPolyFillMode`, `GetStretchBltMode`, `GetSystemPaletteUse`, `IsValidEnhMetaRecordOffExt`, `ModifyWorldTransform`, `OffsetClipRgn`, `PlayEnhMetaFileRecord`, `PlayMetaFileRecord`, `PolyBezier`, `PolyDraw`, `PolyPolygon`, `PolyPolyline`, `PolylineTo`, `PtVisible`, `ResizePalette`, `ScaleRgn`, `SetArcDirection`, `SetBitmapBits`, `SetColorAdjustment`, `SetMapperFlags`, `SetMiterLimit`, `SetPaletteEntries`, and `SetTextJustification` (bringing `gdi32.dll` to 61 shimmed forwarder exports).
  - **`user32.dll` (1 export):** `MapVirtualKeyExA` (bringing `user32.dll` to 20 shimmed forwarder exports).
  - **`shell32.dll` (3 exports):** `SHGetPathFromIDListW`, `DragQueryFileW`, and `SHGetSpecialFolderLocation`.
  - **`winspool.drv` & `winmm.dll` (2 delay-loaded exports):** `GetJobA` and `PlaySoundA`.
- **Broken PE Forwarder Redirection (`shell32.dll` $\rightarrow$ `windows.storage.dll.*`):** On stock Nano Server 2025, `shell32.dll` already exports `SHGetPathFromIDListW`, `DragQueryFileW`, and `SHGetSpecialFolderLocation`, but as **dangling forwarder strings** pointing to `windows.storage.dll.*` (a desktop shell DLL absent from Nano Server), causing `ntdll!LdrpSnapModule` to fail with `STATUS_ORDINAL_NOT_FOUND` / `ERROR_PROC_NOT_FOUND (127)` when loading `mfc100u.dll`. `install_sta_shim.exe` (`PatchPeFileExports` and `VerifyPatchedPe`) now detects existing forwarders targeting unavailable modules and redirects them in-place to `nanoserver_sta_shim.<ExportName>`, while removing `SHELL32` and `gdiplus` from `HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\KnownDLLs`.

---

## ✨ What's New in `v1.4.0`

Container revision **`1.4.0`** adds end-to-end support for **legacy 32-bit Visual Basic 6 (`msvbvm60.dll`) ActiveX/COM calculation libraries** and **registration-free embedded `TYPELIB` resolution** on Windows Nano Server 2025 (see [`CHANGELOG.md`](./CHANGELOG.md) and [Breakthrough #4 below](#6-breakthrough-4-running-legacy-32-bit-visual-basic-6-msvbvm60dll-activexcom-libraries--registration-free-typelib-redirection)):

- **Bundled 32-Bit Visual Basic 6 Runtime (`msvbvm60.dll`):** Pre-installed into `C:\Windows\SysWOW64\msvbvm60.dll` by `install_sta_shim.exe` across all five WoW64-enabled images (`aspnet-x86`, `iis-aspnet-x64`, `iis-aspnet-x86`, `iis-netfx-x64`, `iis-netfx-x86`).
- **35 Additional Static PE Forwarder Exports (`user32.dll`, `gdi32.dll`, `ole32.dll`):** Rebuilds PE export tables in `System32\forwarders` and `SysWOW64\forwarders` to include 16 `user32.dll` DDE functions (`DdeInitializeA`, `DdeClientTransaction`, etc.), 14 `gdi32.dll` drawing/region/palette functions (`CreateBitmapIndirect`, `CreateHalftonePalette`, `EnumFontsA`, etc.), and 5 `ole32.dll` OLE1/link functions (`CoIsOle1Class`, `OleCreateLink`, etc.) so `ntdll!LdrpSnapModule` resolves every static import of `msvbvm60.dll`.
- **Full ANSI Windowing, Class Registration, Message Queue & Clipboard Shims (`*A`):** Implements `RegisterClassA`, `RegisterClassExA`, `UnregisterClassA`, `GetClassInfo[Ex]A`, `GetClassNameA`, `Get/SetClassLongA`, `CreateWindowExA`, `DefWindowProcA`, `CallWindowProcA`, `Get/SetWindowLong[Ptr]A`, `PeekMessageA`, `GetMessageA`, `DispatchMessageA`, `PostMessageA`, `PostThreadMessageA`, `SendMessageA`, `RegisterClipboardFormatA`, and `GetClipboardFormatNameA` atop the user-mode STA window engine, including Win32-accurate `GetClassInfoExA/W` handling for callers that pass an uninitialized `WNDCLASSEX.cbSize` (such as `msvbvm60.dll` probing `"VBBubble"` when initializing a second STA worker thread).
- **Headless 96-DPI GDI & Screen Metric Shims (`gdi32.dll` + `user32.dll`):** Hooks `gdi32.dll` delay-load tables (`ext-ms-win-rtcore-gdi-*` and `ext-ms-win-gdi-*`) and implements `GetDC`, `GetDeviceCaps` (`LOGPIXELSX = 96`, `LOGPIXELSY = 96`), `GetStockObject`, `GetSystemMetrics`, `SelectObject`, `DeleteObject`, `GetTextMetricsA/W`, `CreateFontIndirectA/W`, and system color brushes so `msvbvm60.dll`'s internal STA context initialization (`VBBubbleRT6`, `VBFocusRT6`, `IDEOwner`) succeeds instead of aborting with `E_FAIL (0x80004005)`.
- **Registration-Free Embedded TypeLib Redirection (`SxsOleAut32RedirectTypeLibrary`):** Hooks `oleaut32.dll`'s delay-loaded `ext-ms-win-sxs-oleautomation-l1-1-0` contract and scans loaded process modules for embedded `TYPELIB` PE resources via `LoadTypeLibEx(..., REGKIND_NONE, ...)`, resolving `IDispatch` and dual-interface `ITypeInfo` marshaling (`LoadRegTypeLib`) in memory without `HKCR\TypeLib` registry keys or `sxs.dll` (`TYPE_E_LIBNOTREGISTERED 0x8002801D` eliminated).

---

## ✨ What's New in `v1.3.0`

Container revision **`1.3.0`** completes the full [Roundtable review (`R01`–`R26`, `N01`–`N06`)](./docs/issues/roundtable-2026-10-29.md) and is release-qualified across all six flavours (see [`CHANGELOG.md`](./CHANGELOG.md), [`docs/roundtable-fix-validation.md`](./docs/roundtable-fix-validation.md), and [`docs/benchmarks/README.md`](./docs/benchmarks/README.md)):

- **128x–154x Faster Shimmed API-Set Queries & 2.22x Faster COM STA Init (`R17`/`R19`):** Per-module `HasAppliedState` caching, no-op `VirtualProtect` skipping, and explicit `NanoServerStaShim_Refresh()` invalidation after external IAT resets.
- **Race-Free Cross-Thread `SendMessageW` & Queue Lifetime (`R01`, `R05`–`R09`):** Strict owner-thread dispatch via `std::shared_ptr<PendingSendMessage>`, nested incoming send servicing during waits, owner-thread timers (`SetTimer`/`KillTimer`), typed `GetQueueStatus` bits, `MsgWaitForMultipleObjectsEx` wake masks (`MWMO_INPUTAVAILABLE`, `MWMO_ALERTABLE`, `MWMO_WAITALL`), descendant `HWND` filtering, persistent `WM_QUIT` re-posting, and FLS thread-exit cleanup.
- **Full Window Creation/Destruction Lifecycle & Class Atoms (`R03`, `R04`, `R10`, `N01`, `N03`):** `WM_NCCREATE`/`WM_CREATE`/`WM_DESTROY`/`WM_NCDESTROY` notifications, bounded `cbWndExtra` access (`Get/SetWindowLong[Ptr]W`), module-scoped window classes with shared/reusable atoms (`GetClassInfo[Ex]W`, `GetClassNameW`), and `CallWindowProcW` chaining.
- **Foreground IIS Service Monitor (`iis_service_monitor.exe`, `R14`):** Replaces `cmd /c ping -t` as `CMD` across all four IIS images (`iis-aspnet-x64`, `iis-aspnet-x86`, `iis-netfx-x64`, `iis-netfx-x86`), starting `WAS` and `W3SVC`, clearing SCM failure auto-restart actions, and exiting nonzero (terminating lingering `w3wp.exe` / service host processes) if either service stops or loses its host process.
- **Hardened Installer, Dockerfiles & Control Flow Guard (`R02`, `R11`–`R16`, `R18`, `R21`):** Staged `.new`/`.orig` PE patching with rollback, `--require-wow64` enforcement, `FILE_FLAG_BACKUP_SEMANTICS` for Nano Server's `System32\forwarders` ACLs, read-only `inetsrv\config\schema` handling and `RX` ACL grants in `iis-netfx-*`, `/guard:cf` across all native binaries, and ordinary-import native regression tests (`NativeShimRegression.exe`).

---

## 🔬 Deep Dive: [`AdaskoTheBeAsT.Interop.Unmanaged`](https://github.com/AdaskoTheBeAsT/AdaskoTheBeAsT.Interop.Unmanaged) & [`AdaskoTheBeAsT.Interop.COM`](https://github.com/AdaskoTheBeAsT/AdaskoTheBeAsT.Interop.COM) on Nano Server 2025

| Interop Mechanism | Status on Nano Server 2025 | Technical Details |
| :--- | :--- | :--- |
| ✅ **Plain Native DLLs via [`AdaskoTheBeAsT.Interop.Unmanaged`](https://github.com/AdaskoTheBeAsT/AdaskoTheBeAsT.Interop.Unmanaged)** | **Available for compatible headless DLLs (`x86` & `x64`)** | Standard C/C++/Delphi/PowerBasic/Fortran DLL loading (`LoadLibrary` / `GetProcAddress` / `FreeLibrary`) works natively in both 32-bit (`SysWOW64`) and 64-bit (`System32`). *(Tip: If your native DLL links against the Visual C++ Redistributable like `vcruntime140.dll` / `msvcp140.dll`, copy those CRT DLLs next to your native DLL.)* |
| ⚠️ **SxS Registration-Free COM via `CreateActCtxW` (`*.manifest`)** | **Blocked by `apisetschema.dll` (even if `sxs.dll` is copied)** | `KernelBase!CreateActCtxW` checks `IsCreateActCtxWWorkerPresent()` (`ext-ms-win-kernel32-sidebyside-l1-1-0`) in the kernel-mapped `apisetschema.dll` *before* calling `sxs.dll`, returning `ERROR_INVALID_FUNCTION (1)`. Copying Server Core's `apisetschema.dll` or `sxssrv.dll` breaks container silo boot (`0xc0370111` at `hcs::System::Start`) because Server Core's schema redirects console/windowing API sets away from Nano Server's headless `coniosrv.dll`. |
| ✅ **Registration-Free COM with `.manifest` via `DllGetClassObject` + `CoRegisterClassObject` Fallback** | **Exercised by the included COM fixtures** | Verified with `NativeCOM.dll` + `NativeCOM.manifest`: when `CreateActCtxW` returns `ERROR_INVALID_FUNCTION (1)`, parsing `<comClass clsid="{...}"/>` from the `.manifest` file, calling `DllGetClassObject` on the COM DLL, and registering the `IClassFactory` in-memory via `combase!CoRegisterClassObject(..., CLSCTX_INPROC_SERVER, REGCLS_MULTIPLEUSE, out cookie)` allows `new StringConcatenatorClass()` (`CoCreateInstance`) to succeed with `S_OK` on both `x86` and `x64` Nano Server without `regsvr32` or OS modifications! |
| ✅ **32-Bit Visual Basic 6 (`msvbvm60.dll`) ActiveX/COM DLLs & Registration-Free `IDispatch` TypeLib Marshaling** | **Supported in all 5 WoW64-enabled images (`v1.4.0+`)** | Pre-installs `SysWOW64\msvbvm60.dll`, adds 35 missing `user32.dll` (DDE), `gdi32.dll`, and `ole32.dll` PE forwarder exports, provides ANSI window/class/message/clipboard and headless 96-DPI GDI shims for VB6 runtime startup (`VBBubbleRT6`, `VBFocusRT6`, `IDEOwner`), and redirects `oleaut32!LoadRegTypeLib` (`SxsOleAut32RedirectTypeLibrary`) to embedded `TYPELIB` PE resources via `LoadTypeLibEx(..., REGKIND_NONE, ...)`. |
| ✅ **32-Bit Visual C++ 10.0 / MFC 10.0 (`mfc100u.dll`, `mfc100.dll`, `atl100.dll`, `msvcr100.dll`, `msvcp100.dll`) & GDI+ (`gdiplus.dll`) Native Calculation DLLs** | **Supported in all 5 WoW64-enabled images (`v1.5.0+`)** | Pre-installs `msvcr100.dll`, `msvcp100.dll`, `atl100.dll`, `mfc100.dll`, `mfc100u.dll`, `msimg32.dll`, and `gdiplus.dll` into `SysWOW64`, adds 46 missing exports across `gdi32.dll`, `user32.dll`, `shell32.dll`, `winspool.drv`, and `winmm.dll`, and redirects broken `shell32.dll` forwarders (`windows.storage.dll.*`) to `nanoserver_sta_shim.dll`. |
| ✅ **32-Bit Embarcadero / Borland Delphi VCL (`Vcl.Forms`, `Vcl.Controls`, `Vcl.Graphics`, `Winapi.FlatSB`, `Winapi.MMSystem`) Calculation DLLs** | **Supported across all images (`v1.6.0+`)** | Adds 22 missing Delphi VCL forwarder exports across `gdi32.dll`, `user32.dll`, `ole32.dll`, `comctl32.dll` (12 `FlatSB_*` exports), and `winmm.dll` (`sndPlaySoundA/W` alongside `PlaySoundA`), provides 11 headless monitor and 96-DPI exports for a synthetic `1024x768` primary monitor (`EnumDisplayMonitors`, `MonitorFromPoint/Rect/Window`, `GetMonitorInfoA/W`, `GetSystemMetricsForDpi`, `GetDpiForMonitor/Internal/System/Window`), and hooks `SHCore.dll` delay-load tables so `TScreen` and `TCustomForm` initialize cleanly in headless containers. |
| **Single-Threaded Apartment (`STA`) and Win32 message pumping** | **Scoped headless implementation, not full Win32 parity** | Native OS-level shimming and the external managed NuGet shim are separate implementations. See the support table below and run the native and managed regression suites for your build. Exact unshimmed failure codes, including `E_NOTIMPL`, depend on the OS build and call path and are not guaranteed here. |

### Native STA shim support and limitations

This table describes the native implementation, not complete Win32 compatibility or
a performance guarantee. The native regressions must pass on the built images before
release. See [roundtable fix validation](docs/roundtable-fix-validation.md) for the
current validation status. The managed NuGet shim is a separate implementation.

The 2026-10-30 checkpoint is **release-qualified across all six images**. Native
probes, all four managed COM/STA modes (`net10.0` and `net481`), fresh IIS builds,
and `WAS`/`W3SVC` host-loss qualification pass across all six flavours; see
[roundtable fix validation](docs/roundtable-fix-validation.md) and
[performance benchmarks](docs/benchmarks/README.md).

| Area | Native shim support | Limits |
| :--- | :--- | :--- |
| Unicode classes and headless windows (R03, R10, N03) | Instance-scoped and global registration, shared/bounded/reusable name atoms, class queries, subclass chaining, creation context and lifecycle notifications, owner-only destruction | Predefined classes use a default headless procedure, not full Windows control implementations. No visible desktop or cross-process windows. |
| Window data (R04) | `Get/SetWindowLongW` use 4-byte extra-byte access; pointer variants use pointer width; accesses stay within declared `cbWndExtra` | Only the documented indexes in the export table are handled. Window property APIs (`SetPropW`, `GetPropW`, `RemovePropW`) are not implemented. |
| Sends, posts, filters and quit (R01, R07, R09, N01) | Same-thread sends dispatch directly; cross-thread sends wait for owner dispatch and service incoming sends. Pending sends cancel on destruction/exit. Filters include descendants; quit state ignores filters. | A non-pumping owner can block `SendMessageW` indefinitely, as there is no timeout. `SendMessageTimeoutW`, broadcasts and cross-process messaging are not implemented. Explicitly posted `WM_QUIT` also uses synthetic quit state. |
| Queue lifetime (R08) | Only an owner creates its queue; FLS cleanup removes its windows, timers and queued work at normal thread exit | Posting to another thread without an initialized queue fails. Forced thread termination and fiber-hosted workloads are not qualified. |
| Timers, waits and queue status (R05, R06) | Lazy owner-thread deadlines, low-priority `WM_TIMER`, replacement/cancellation, typed current/changed queue bits, wake masks and the three documented MWMO flags | Timer delivery requires pumping and is not real-time; coalescing tolerance is ignored. Wait-all uses bounded waits to keep servicing sent messages. No physical input or painting subsystem. |
| ANSI window, class, message and clipboard APIs (`v1.4.0+`) | `RegisterClass[Ex]A`, `UnregisterClassA`, `GetClassInfo[Ex]A`, `GetClassNameA`, `Get/SetClassLongA`, `CreateWindowExA`, `DefWindowProcA`, `CallWindowProcA`, `Get/SetWindowLong[Ptr]A`, `Peek/Get/Dispatch/Post/SendMessageA`, `PostThreadMessageA`, and `Register/GetClipboardFormat[Name]A` bridged to the user-mode STA window engine | Headless STA windowing and message dispatch only; does not translate complex message-specific ANSI/Unicode `lParam` structures beyond `WM_NCCREATE`/`WM_CREATE`. |
| Headless GDI, screen metrics, DDE & OLE1 forwarders (`v1.4.0+`) | 96-DPI headless device contexts (`GetDC`, `GetDeviceCaps`, `GetStockObject`, `GetSystemMetrics`, `SelectObject`, `DeleteObject`, `GetTextMetricsA/W`, `GetSysColorBrush`) plus static PE forwarders across `user32.dll` (DDE), `gdi32.dll`, and `ole32.dll`. `GetCharABCWidthsFloatW` returns fixed `(0, 8, 0)` advances; `ResetDCW` keeps a synthetic DC unchanged when no `DEVMODEW` is supplied. | Synthetic handles and fixed 96-DPI/font metrics for headless runtime startup (`msvbvm60.dll`, VCL, ATL). No font measurement, printer settings, physical display, GDI rendering, or DDE conversation transport. |
| Visual C++ 10.0 / MFC 10.0, GDI+ & `shell32.dll` broken-forwarder redirection (`v1.5.0+`) | Pre-installed 32-bit `msvcr100.dll`, `msvcp100.dll`, `atl100.dll`, `mfc100.dll`, `mfc100u.dll`, `msimg32.dll`, and `gdiplus.dll` in `SysWOW64`; 40 additional `gdi32.dll` path/transform/metafile/region/palette exports, `user32!MapVirtualKeyExA`, `winspool.drv!GetJobA`, `winmm!PlaySoundA`, and redirection of `shell32.dll`'s broken `windows.storage.dll.*` forwarders (`SHGetPathFromIDListW`, `DragQueryFileW`, `SHGetSpecialFolderLocation`) | Headless compatibility stubs so `mfc100u.dll`, `mfc100.dll`, and `gdiplus.dll` load and initialize cleanly in headless containers; does not provide interactive shell dialogs, printing, audio playback, or full metafile rendering. |
| Embarcadero / Borland Delphi VCL exports, headless primary monitor & per-monitor DPI (`v1.6.0+`) | 22 additional PE forwarder exports across `gdi32.dll` (`CopyEnhMetaFileW`, `GetEnhMetaFileDescriptionA/W`, `GetTextCharacterExtra`), `user32.dll` (`LoadCursorFromFileA/W`, `SetGestureConfig`), `ole32.dll` (`IsEqualGUID`), `comctl32.dll` (12 `FlatSB_*` exports), and `winmm.dll` (`sndPlaySoundA/W` + `PlaySoundA` forwarder patching); 11 monitor/DPI exports providing a synthetic `1024x768` primary monitor (`HMONITOR = 0x00010001`, `EnumDisplayMonitors`, `MonitorFromPoint/Rect/Window`, `GetMonitorInfoA/W`) and 96-DPI scaling (`GetSystemMetricsForDpi`, `GetDpiForMonitor/Internal/System/Window` + `SHCore.dll` delay-load hooking) | Single synthetic 96-DPI primary monitor (`\\.\DISPLAY1`) for headless VCL `TScreen` / `TCustomForm` initialization; does not emulate multi-monitor topologies or dynamic DPI changes. |
| Registration-free TypeLib redirection (`v1.4.0+`) | Hooks `oleaut32.dll` (`ext-ms-win-sxs-oleautomation-l1-1-0!SxsOleAut32RedirectTypeLibrary`) and scans loaded modules in the current process for embedded `TYPELIB` resources matching the requested `LIBID` via `LoadTypeLibEx(..., REGKIND_NONE, ...)` | Resolves `TYPELIB` resources embedded in already-loaded process DLLs; external standalone `.tlb` files that are not loaded as modules require explicit loading or registry entries. |
| Hook memory protection (R17, R19) | Serialized writes, no-op skipping, derived-address bounds checks and original page-protection restoration | Non-executable data pages become writable without execute access. An already-executable page may briefly become writable and executable. This is not a blanket W^X guarantee. |

The managed suite's `NanoServerWindowManager` tests cover the NuGet package's
behavior, including duplicate registration and timeout fallback. They are not
native shim conformance tests.

The native and managed shims keep separate class/window state. Select a provider
before COM/window initialization and use a new process when changing providers.
Refreshing hooks does not migrate cached COM atoms or existing windows. The mode
runners retain every test, but run each of the two process-wide provider-switching
tests in its own process. Those tests verify settings and interception, not live
state migration.

### 🎛️ Toggling the OS-Level and Library-Level Shims (for Testing & Diagnostics)

Both the container-level native STA shim (`nanoserver_sta_shim.dll`) and the `AdaskoTheBeAsT.Interop.COM` library-level shims can be independently toggled off via environment variables or at runtime via `NanoServerOptions`:

| Environment Variable / API | Target | Effect when Set to `1` / `true` |
| :--- | :--- | :--- |
| `NANOSERVER_DISABLE_STA_SHIM=1` | **OS-Level Native Shim** (`nanoserver_sta_shim.dll` in `System32` & `SysWOW64`) | Disables the container's native IAT and delay-load hooks on `combase.dll`, `ole32.dll`, `user32.dll`, `gdi32.dll`, `oleaut32.dll`, and `shcore.dll` (and exports `NanoServerStaShim_RestoreOriginal()` / `NanoServerStaShim_Refresh()` so managed code can toggle it dynamically). |
| `ADASKO_NANOSERVER_DISABLE_STA_SHIM=1` / `NanoServerOptions.EnableStaShim = false` | **Library-Level In-Process STA Shim** (`AdaskoTheBeAsT.Interop.COM`) | Disables `AdaskoTheBeAsT.Interop.COM`'s built-in managed STA & Win32 message-queue shim (`NanoServerStaShim`). When both switches are set, the shims are disabled; do not assume a particular unshimmed HRESULT without a control on the selected OS build. |
| `ADASKO_NANOSERVER_DISABLE_SXS_FALLBACK=1` / `NanoServerOptions.EnableSxsFallback = false` | **Library-Level SxS Manifest Fallback** (`AdaskoTheBeAsT.Interop.COM`) | Disables the automatic `DllGetClassObject` + `CoRegisterClassObject` manifest fallback when `CreateActCtxW` fails on Nano Server. |

### ⚖️ Which Method Is Better: OS-Level Container Shim (`nanoserver_sta_shim.dll`) vs. `AdaskoTheBeAsT.Interop.COM` In-Process Shim?

Earlier managed-mode runs passed their selected cases, but did not assert the native contracts behind R01 to R10. The two shims operate at different layers; those historical passes do not establish full compatibility:

| Criterion | OS-Level Native Shim (`nanoserver_sta_shim.dll` in Container) | Library-Level In-Process Shim (`AdaskoTheBeAsT.Interop.COM`) |
| :--- | :--- | :--- |
| **Initialization timing** | Loaded with the patched forwarders, before managed startup in that loading path. Qualify early native COM initialization on the target image. | Loaded when the NuGet package initializes. Exact timing depends on the runtime. |
| **Call path** | Native C++ calls with no managed callback transition for the implemented message APIs. See [measured benchmarks](docs/benchmarks/README.md) for microbenchmark and mode comparisons. | Uses managed callbacks for its in-process shim. Validate callback lifetime and startup ordering for the application. |
| **Scope** | Process-wide for the hooked API/import paths, including native callers. This is not support for arbitrary Win32 APIs or every dynamically resolved import. | Applies to processes that load and enable the package. |
| **Registration-free COM** | Does not parse manifests. The application needs its own factory registration, suitable COM registration, or another fallback. | Provides a limited in-process `<file>` / `<comClass>` factory-registration fallback, not full SxS assembly binding. |
| **Installation** | Requires container system DLL changes by `install_sta_shim.exe`. | Does not require that native installer; its behavior is that of the pinned external package. |

#### Choosing a shim

Use the native shim when its supported headless contracts fit the application and
early native initialization is needed. Use the managed package for its documented
COM lifetime and manifest-fallback features. When both are loaded, verify which
implementation receives each call instead of assuming their behavior is identical.
Neither choice provides general GUI compatibility; for measured microbenchmark,
COM mode, and multi-worker STA workload comparisons across `v1.3.0`, `v1.2.0`, and
Windows Server Core `ltsc2025`, see [`docs/benchmarks/README.md`](./docs/benchmarks/README.md).

---

## 📊 Performance Benchmarks (`v1.3.0` vs. `v1.2.0` vs. Windows Server Core `ltsc2025`)

Full benchmark methodology, raw logs, and C++/PowerShell harness sources are documented in [**`docs/benchmarks/README.md`**](./docs/benchmarks/README.md) and [**`docs/roundtable-fix-validation.md`**](./docs/roundtable-fix-validation.md).

### 1. Native `nanoserver_sta_shim.dll` Microbenchmarks (`x64` & `x86`)

Caching per-module hook state (`HasAppliedState`, `R17`/`R19`), skipping no-op `VirtualProtect` syscalls, and tracking queue status bits in user mode (`R06`/`R08`) yielded dramatic hot-path speedups in `v1.3.0` while eliminating the `v1.2.0` 50 ms cross-thread `SendMessageW` wrong-thread fallback (`R01`):

| Benchmark Operation | Arch | Native Server Core (`ltsc2025`) | Nano Server `v1.2.0` | Nano Server `v1.3.0` | `v1.3.0` vs. `v1.2.0` | `v1.3.0` vs. Server Core |
| :--- | :---: | ---: | ---: | ---: | ---: | ---: |
| **`ApiSetQuery_50k`**<br>50,000 queries on shimmed `ext-ms-win-ntuser-window-l1-1-0` (`R17`/`R19`) | `x64`<br>`x86` | *(unhooked)*<br>*(unhooked)* | `40,174.82 ms`<br>`49,941.56 ms` | **`261.57 ms`**<br>**`390.65 ms`** | **153.6x faster** (`-99.35%`)<br>**127.8x faster** (`-99.22%`) | — |
| **`COM_STA_InitUninit_5k`**<br>5,000 `CoInitializeEx(COINIT_APARTMENTTHREADED)` + `CoUninitialize` cycles | `x64`<br>`x86` | `136.66 ms`<br>`319.21 ms` | `84.77 ms`<br>`64.55 ms` | **`38.13 ms`**<br>**`56.58 ms`** | **2.22x faster** (`-55.0%`)<br>**1.14x faster** (`-12.4%`) | **3.58x faster** (`-72.1%`)<br>**5.64x faster** (`-82.3%`) |
| **`WindowCreateDestroy_10k`**<br>10,000 `CreateWindowExW(HWND_MESSAGE)` + `DestroyWindow` cycles (`R03`/`R10`) | `x64`<br>`x86` | `114.05 ms`<br>`291.95 ms` | `3.60 ms`<br>`2.26 ms` | **`3.31 ms`**<br>**`5.71 ms`** | **1.09x faster**<br>`0.40x` *(4 `R03` msgs)* | **34.5x faster** (`-97.1%`)<br>**51.2x faster** (`-98.0%`) |
| **`PostPeekDispatch_200k`**<br>200,000 `PostMessageW` + `MsgWait` + `PeekMessageW` + `DispatchMessageW` (`R06`/`R08`) | `x64`<br>`x86` | `492.34 ms`<br>`576.97 ms` | `160.91 ms`<br>`234.94 ms` | **`82.48 ms`**<br>**`133.17 ms`** | **1.95x faster** (`-48.7%`)<br>**1.76x faster** (`-43.3%`) | **5.97x faster** (`-83.2%`)<br>**4.33x faster** (`-76.9%`) |
| **`SendMessageCrossThread_20k`**<br>20,000 cross-thread synchronous STA `SendMessageW` calls (`R01`/`R08`) | `x64`<br>`x86` | `197.10 ms`<br>`321.15 ms` | `124.51 ms`<br>`183.31 ms` | **`128.88 ms`**<br>**`181.92 ms`** | `0.97x`<br>**1.01x faster** | **1.53x faster** (`-34.6%`)<br>**1.77x faster** (`-43.4%`) |
| **`Concurrent10ThreadPumps_200k`**<br>10 STA threads × 20,000 messages = 200,000 messages (`R08`/`R24`) | `x64`<br>`x86` | `2,595.65 ms`<br>`2,898.08 ms` | `763.04 ms`<br>`898.08 ms` | **`816.75 ms`**<br>**`704.42 ms`** | `0.93x`<br>**1.27x faster** (`-21.6%`) | **3.18x faster** (`-68.5%`)<br>**4.11x faster** (`-75.7%`) |

### 2. Managed `AdaskoTheBeAsT.Interop.COM.Test` Suite Across All 6 Flavours

| Flavour / Target Framework | Tests | Native Server Core (`ltsc2025`) | Nano Server `v1.3.0` Mode 1 (Default: OS + Library Shim) | Nano Server `v1.3.0` Mode 2 (OS Shim Only) | Nano Server `v1.3.0` Mode 3 (Library Shim Only) | Mode 2 vs. Server Core |
| :--- | :---: | ---: | ---: | ---: | ---: | ---: |
| **`nanoserver-aspnet-x64`** (`net10.0\|x64`) | 172 | `448 ms` | `486 ms` | **`406 ms`** | `427 ms` | **1.10x faster** (`-9.4%`) |
| **`nanoserver-aspnet-x86`** (`net10.0\|x86`) | 172 | `583 ms` | `531 ms` | **`492 ms`** | `477 ms` | **1.18x faster** (`-15.6%`) |
| **`nanoserver-iis-aspnet-x64`** (`net10.0\|x64`) | 172 | `448 ms` | `450 ms` | **`409 ms`** | `389 ms` | **1.10x faster** (`-8.7%`) |
| **`nanoserver-iis-aspnet-x86`** (`net10.0\|x86`) | 172 | `583 ms` | `561 ms` | **`532 ms`** | `487 ms` | **1.10x faster** (`-8.7%`) |
| **`nanoserver-iis-netfx-x64`** (`net481\|x64`) | 173 | `720 ms` | `842 ms` | **`824 ms`** | `830 ms` | `0.87x` (`+104 ms`) |
| **`nanoserver-iis-netfx-x86`** (`net481\|x86`) | 173 | `599 ms` | `683 ms` | **`665 ms`** | `681 ms` | `0.90x` (`+66 ms`) |

### 3. Real-World 200-Test `AhuNew` Suite (32-Bit Delphi `CoilLib` STA Worker Pool & ASP.NET Core Minimal API)

Running all 200 engineering and interop tests directly via the 32-bit `.NET 10.0.14` host (`C:\Program Files (x86)\dotnet\dotnet.exe`) inside `--isolation=process --cpus 10` demonstrates full execution-speed parity with Native Windows Server Core (`ltsc2025`) at ~13% of the compressed image size:

| Benchmark Metric | Nano Server `v1.3.0` (`aspnet-x86`) | Nano Server `v1.2.0` (`aspnet-x86`) | Original Server Core (`ltsc2025`) | Server Core .NET 10 SDK (`ltsc2025`) |
| :--- | ---: | ---: | ---: | ---: |
| **Total 200-Test Suite (Cold / Warm)** | **`14.56 s` / `14.37 s`** | `14.35 s` / `14.14 s` | `14.70 s` / `14.85 s` | `14.60 s` / `14.59 s` |
| **10-Worker STA Pool — Water (`200` concurrent)** | **`285.51 ms` (`700.5 calc/s`, `4.62x`)** | `299.55 ms` (`667.7 calc/s`, `4.31x`) | `305.36 ms` (`655.0 calc/s`, `4.18x`) | `284.56 ms` (`702.8 calc/s`, `4.59x`) |
| **10-Worker STA Pool — Freon (`200` concurrent)** | **`338.23 ms` (`591.3 calc/s`, `5.00x`)** | `383.64 ms` (`521.3 calc/s`, `3.93x`) | `358.21 ms` (`558.3 calc/s`, `4.18x`) | `301.07 ms` (`664.3 calc/s`, `5.51x`) |
| **10-Worker STA Pool — Condensing (`200` concurrent)** | **`259.79 ms` (`769.8 calc/s`, `4.87x`)** *(warm)* | `251.84 ms` (`794.1 calc/s`, `5.11x`) | `273.21 ms` (`732.1 calc/s`, `5.23x`) | `261.07 ms` (`766.1 calc/s`, `5.09x`) |
| **10-Worker STA Pool — Glycol (`40` concurrent)** | **`176.18 ms` (`227.0 calc/s`, `4.73x`)** | `193.82 ms` (`206.4 calc/s`, `3.96x`) | `173.85 ms` (`230.1 calc/s`, `4.24x`) | `228.14 ms` (`175.3 calc/s`, `3.28x`) |
| **ASP.NET Core Minimal API — 1-Worker (`120` HTTP reqs)** | **`807.04 ms` (`148.7 req/s`, `6.73 ms/req`)** | `819.80 ms` (`146.4 req/s`, `6.83 ms/req`) | `807.16 ms` (`148.7 req/s`, `6.73 ms/req`) | `811.20 ms` (`147.9 req/s`, `6.76 ms/req`) |
| **ASP.NET Core Minimal API — 10-Worker (`120` HTTP reqs)** | **`124.09 ms` (`967.0 req/s`, `1.03 ms/req`)** | `118.30 ms` (`1014.4 req/s`, `0.99 ms/req`) | `124.84 ms` (`961.2 req/s`, `1.04 ms/req`) | `122.25 ms` (`981.6 req/s`, `1.02 ms/req`) |

---

## 🧰 The Complete `AdaskoTheBeAsT.Interop.*` Ecosystem for Native & COM Workloads

When you integrate mission-critical native code—whether C, C++, Delphi, Fortran, PowerBasic, or legacy 32-bit/64-bit COM/ActiveX components—into a modern cloud-native .NET service, raw `DllImport` or `new MyComClass()` is only 10% of the problem. The remaining 90% is **deterministic lifetime management, thread affinity, STA message pumping, session recycling, and isolation**.

The four `AdaskoTheBeAsT.Interop.*` libraries form a layered architecture designed to solve each of those failure modes cleanly across `.NET 8`, `.NET 9`, `.NET 10`, and `.NET Framework 4.7.2–4.8.1`:

```
┌───────────────────────────────────────────────────────────────────────────────────┐
│  Application / ASP.NET Core / Worker Service (DI, Hosting, OpenTelemetry)         │
├───────────────────────────────────────────────────────────────────────────────────┤
│  1. AdaskoTheBeAsT.Interop (Execution / DI / Hosting)                             │
│     • ExecutionWorker<TSession> & ExecutionWorkerPool<TSession> (UseStaThread)    │
│     • Pooled IValueTaskSource<T> (ExecuteValueAsync), LeastQueued / RoundRobin    │
│     • Session recycling (MaxOperationsPerSession & RecycleSessionAfterExecution)  │
├─────────────────────────────────────────┬─────────────────────────────────────────┤
│  2. AdaskoTheBeAsT.Interop.Threading    │  3. AdaskoTheBeAsT.Interop.COM          │
│     • SingleThreadedApartmentTask-      │     • Executor.Execute (STA/MTA + SxS)  │
│       Scheduler & RunCooperativeAsync   │     • ComObjectHandle<T> (LIFO release) │
│     • StaYield (bounded message pump    │     • Registration-free SxS + Nano      │
│       inside long native loops)         │       Server CoRegisterClassObject      │
│     • MutexHelper.RunInMutex (cross-    │     • Built-in NanoServerStaShim +      │
│       process serialization)            │       bounded 256-msg Win32 pump        │
├─────────────────────────────────────────┴─────────────────────────────────────────┤
│  4. AdaskoTheBeAsT.Interop.Unmanaged                                              │
│     • UnmanagedLibrary & SafeLibraryHandle (LoadLibraryEx / NativeLibrary)        │
│     • Typed delegate binding (GetUnmanagedFunction<T>) & IL Calli raw thunks      │
│     • DelegatePin (PinConcreteDelegate / PinDelegate for reverse callbacks)       │
└───────────────────────────────────────────────────────────────────────────────────┘
```

### 1. [`AdaskoTheBeAsT.Interop.Unmanaged`](https://github.com/AdaskoTheBeAsT/AdaskoTheBeAsT.Interop.Unmanaged) — Native DLL Loader, `calli` Thunks & Callback Pinning

Use this when you have plain native DLLs (`.dll` / `.so` / `.dylib`) whose paths come from configuration, whose exports vary by customer SDK version, or that need to invoke managed callbacks without GC-collected-delegate crashes:

- **Deterministic Module Ownership (`UnmanagedLibrary` / `SafeLibraryHandle`):** Wraps `LoadLibraryExW` (with explicit `LoadLibraryFlags` search policies on Windows) and `FreeLibrary` in a deterministic `SafeHandle` scope instead of permanently pinning DLLs in the process via static `DllImport`.
- **Typed Function Pointers, Raw `calli` Thunks & Optional Probing:** `GetUnmanagedFunction<TDelegate>("ExportName")` binds native exports to strongly-typed `[UnmanagedFunctionPointer]` delegates (returning `null` when an optional symbol is absent in an older SDK), while `GetRawUnmanagedFunction<TDelegate>` emits a cached `DynamicMethod` using `OpCodes.Calli` (`CreateRawCallThunk`) for direct indirect calls.
- **Reverse-Callback Keep-Alive (`DelegatePin` via `PinConcreteDelegate` / `PinDelegate`):** The #1 bug in C# $\leftrightarrow$ C/C++ interop is passing a delegate to native code and having the GC collect the managed delegate before the native callback finishes (because the JIT considers the last C# reference to have ended before the native call returns). `DelegatePin` couples the native `IntPtr` function pointer with `GC.KeepAlive` in a `using` scope, and even emits a dynamic `[UnmanagedFunctionPointer]` proxy assembly (`CreateProxyDelegateType`) when you pass generic `Func<...>` or `Action<...>` delegates.

### 2. [`AdaskoTheBeAsT.Interop.COM`](https://github.com/AdaskoTheBeAsT/AdaskoTheBeAsT.Interop.COM) — Deterministic COM Lifetime, Registration-Free SxS & Nano Server Shims

Use this whenever you touch COM (`IDispatch`, `IUnknown`, VB6/Delphi/ATL/MFC in-proc servers) and want zero leaked RCWs, zero `regsvr32` during deployment, and full Nano Server compatibility:

- **Deterministic LIFO RCW Cleanup (`ComObjectHandle<T>` & `ComObjectHandleContext`):** Never rely on the .NET finalizer thread to release COM objects (which causes cross-thread marshaling deadlocks or hung native DLL unloads). `ComObjectHandleContext` tracks every intermediate COM reference (`Workbooks` $\rightarrow$ `Workbook` $\rightarrow$ `Worksheets` $\rightarrow$ `Range`) and calls `Marshal.FinalReleaseComObject` in strict **reverse (LIFO)** creation order.
- **Registration-Free COM (`Executor.Execute` / `ActivationContext` + Nano Server Fallback):** Activates COM components directly from a side-by-side `.manifest` file (`CreateActCtxW` on Desktop/Server Core, or automatic XML manifest parsing + `DllGetClassObject` + `CoRegisterClassObject` on Nano Server).
- **Bounded Message Pumping (`pumpPendingMessages: true`):** Drains up to `256` queued Win32 messages (`PeekMessageW` / `TranslateMessage` / `DispatchMessageW`) after each execution so STA COM objects that rely on hidden windows or `WM_TIMER` / `WM_USER` notifications never starve or livelock under message floods.

### 3. [`AdaskoTheBeAsT.Interop.Threading`](https://github.com/AdaskoTheBeAsT/AdaskoTheBeAsT.Interop.Threading) — Dedicated STA Schedulers, Cooperative Pumping & Cross-Process Mutexes

Use this when a COM component or thread-affine native library must live across multiple requests on the **exact same OS thread**, or when multiple processes share a single-instance native engine:

- **`SingleThreadedApartmentTaskScheduler` & `SingleThreadedApartmentTask`:** Pins an STA-initialized background thread (`CoInitializeEx(COINIT_APARTMENTTHREADED)`) and serializes synchronous delegates onto it with bounded queue admission (`MaximumPendingWorkItems`) and per-item deadlines (`DefaultWorkItemTimeout`).
- **Cooperative Cancellation & Message Pumping (`RunCooperativeAsync` + `StaYield`):** Long synchronous loops on an STA thread freeze COM marshaling unless the thread pumps its message queue. `staYield.Occasionally()`, `staYield.Sleep(ms, token)`, and `staYield.SpinUntil(...)` use overflow-safe `Stopwatch.GetTimestamp()` math to periodically pump bounded batches of Win32 messages (`NativeMethods.PumpPendingMessages()`) while checking linked caller/timeout/shutdown `CancellationToken`s.
- **Cross-Process Serialization (`MutexHelper.RunInMutex`):** Many legacy native DLLs write to fixed temp files, shared memory segments, or hardware ports. `MutexHelper` serializes work across processes with explicit `Global\` / `Local\` scope, ACL security, and abandoned-mutex policies.

### 4. [`AdaskoTheBeAsT.Interop`](https://github.com/AdaskoTheBeAsT/AdaskoTheBeAsT.Interop) (`AdaskoTheBeAsT.Interop.Execution`) — Production Worker Pools, Session Recycling, DI & OpenTelemetry

Use this at the service architecture layer (ASP.NET Core / Worker Services) to turn fragile single-threaded native engines or COM sessions into high-throughput, self-healing, observable worker pools:

- **`ExecutionWorker<TSession>` & `ExecutionWorkerPool<TSession>`:** Each worker owns a dedicated OS thread (`UseStaThread = true` on Windows) and a native `TSession` created by your `IExecutionSessionFactory<TSession>`. Requests are dispatched across the pool via `LeastQueuedWorkerScheduler` or `RoundRobinWorkerScheduler` with lock-free compare-and-swap (`CAS`) bounded queue admission (`QueueCapacity`).
- **Allocation-Friendly `ExecuteValueAsync`:** Pools internal `IValueTaskSource<T>` work items (backed by `ManualResetValueTaskSourceCore<T>`) on `IExecutionDispatcher<TSession>` so high-frequency native calls avoid per-request `Task` allocations.
- **Self-Healing Session Recycling (`MaxOperationsPerSession` & `ExecutionRequestOptions.RecycleSessionAfterExecution`):** Native C++ and COM components are notorious for slow memory leaks or corrupted internal state after an error. `ExecutionWorker<TSession>` automatically tears down and recreates `TSession` after $N$ operations or on demand—and includes the recycle teardown in the caller's awaitable lifecycle so cleanup failures are never silently swallowed.
- **First-Class DI, Hosting & OpenTelemetry:** `AddExecutionWorkerPool<TSession>()` and `AddExecutionWorkerHostedService<TSession>()` wire the pool into `Microsoft.Extensions.Hosting` (with `Drain` or `CancelPending` shutdown policies) and emit OpenTelemetry spans (`ActivitySource`) and metrics (`Meter`, including leak-free `WeakReference`-tracked `execution.worker.queue_depth`).

### 🧩 End-to-End Blueprint: Combining the Ecosystem in One Service

Here is how these libraries compose when hosting a thread-affine, registration-free STA COM or native calculation engine inside an ASP.NET Core service on Nano Server:

```csharp
using System;
using System.Threading;
using System.Threading.Tasks;
using AdaskoTheBeAsT.Interop.COM;
using AdaskoTheBeAsT.Interop.Execution;
using AdaskoTheBeAsT.Interop.Threading;
using AdaskoTheBeAsT.Interop.Unmanaged;

// 1. Define the per-thread native/COM session owned by each STA worker thread:
public sealed class NativePricingSession : IDisposable
{
    private readonly UnmanagedLibrary _helperDll;
    private readonly StaYield _staYield = new(intervalMs: 15);
    public string ComDllPath { get; }
    public string ManifestPath { get; }

    public NativePricingSession(string helperDllPath, string comDllPath, string manifestPath)
    {
        // Load companion C/C++ helper DLL with explicit lifecycle ownership:
        _helperDll = new UnmanagedLibrary(helperDllPath);
        ComDllPath = comDllPath;
        ManifestPath = manifestPath;
    }

    public decimal CalculatePrice(decimal baseAmount, CancellationToken ct)
    {
        decimal output = 0m;

        // Activate registration-free COM via manifest (uses CoRegisterClassObject on Nano Server)
        // and pump up to 256 pending Win32 messages on completion:
        var result = Executor.Execute(
            ComDllPath,
            ManifestPath,
            () =>
            {
                using var ctx = new ComObjectHandleContext();
                var engine = ctx.Register(new LegacyPricingLib.PricingEngineClass());

                // Keep the STA message queue responsive during multi-step calculation:
                ct.ThrowIfCancellationRequested();
                _staYield.Occasionally();
                output = engine.Compute(baseAmount);
            },
            pumpPendingMessages: true);

        if (!result.Success)
        {
            throw new InvalidOperationException("Native COM pricing failed.", result.Exception);
        }

        return output;
    }

    public void Dispose() => _helperDll.Dispose();
}

// 2. Wire into ExecutionWorkerPool<NativePricingSession> with STA threads & auto-recycling:
//    - UseStaThread = true (runs on Nano Server STA via nanoserver_sta_shim.dll / NanoServerStaShim)
//    - MaxOperationsPerSession = 5_000 (recycles native session every 5,000 calls to prevent native heap bloat)
//    - Pooled ValueTask dispatch via ExecuteValueAsync
```

---

## 🧠 Windows Internals Masterclass: How Nano Server Is Built & How We Engineered Around Its Limits

*Written for systems programmers and senior .NET/C++ engineers who want to understand what actually happens inside `ntdll.dll`, `KernelBase.dll`, `combase.dll`, and the Windows PE loader.*

### 1. How Modern Windows Is Architected: MinWin, OneCore & `PEB->ApiSetMap`

If you grew up on Windows NT 4.0, Windows 2000, or Windows Server 2003, you learned a simple mental model:
- `kernel32.dll` implements base OS services (files, threads, modules, activation contexts).
- `user32.dll` and `gdi32.dll` implement windowing and graphics by issuing system calls into the kernel-mode driver `win32k.sys`.
- `ole32.dll` implements COM and OLE.

Starting with Windows 7 and culminating in Windows 10/11 and Windows Server 2016–2025 (**OneCore**), Microsoft inverted that dependency graph. Legacy DLLs like `kernel32.dll`, `user32.dll`, and `ole32.dll` became thin **umbrella/forwarder facades**, while the real implementations moved into lower-level host binaries (`KernelBase.dll`, `combase.dll`, `win32u.dll`, `ntdll.dll`).

To decouple callers from physical DLL filenames across Desktop, Server Core, Xbox, HoloLens, and Nano Server, Windows introduced **API Sets**—virtual DLL names that start with `api-ms-win-*` or `ext-ms-win-*`:

```
┌────────────────────────────────────────────────────────────────────────────┐
│  Caller Binary (e.g., combase.dll or KernelBase.dll)                       │
│  Imports virtual contract: ext-ms-win-rtcore-ntuser-window-ext-l1-1-0.dll  │
└────────────────────────────────────┬───────────────────────────────────────┘
                                     │
                                     ▼
┌────────────────────────────────────────────────────────────────────────────┐
│  ntdll.dll Loader (LdrpResolveDllName / ApiSetResolveToHost)               │
│  Reads PEB->ApiSetMap (mapped from C:\Windows\System32\apisetschema.dll)   │
└─────────────────┬────────────────────────────────────────┬─────────────────┘
                  │                                        │
     On Desktop / Server Core                       On Nano Server 2025
     (Host target = user32.dll)                     (Host target = EMPTY "")
                  │                                        │
                  ▼                                        ▼
┌───────────────────────────────────┐    ┌───────────────────────────────────┐
│  Binds IAT slot to user32.dll ➡️   │    │  IsRegisterClassWPresent() == 0   │
│  win32u.dll ➡️ win32kfull.sys     │    │  Returns ERROR_INVALID_FUNCTION   │
│  (Ring-0 Kernel Syscall)          │    │  or E_NOTIMPL (0x80004001)        │
└───────────────────────────────────┘    └───────────────────────────────────┘
```

Notice the critical distinction between the two prefixes:
- **`api-ms-win-*` (Core API Sets):** Architectural contracts guaranteed to exist on **every** OneCore OS SKU.
- **`ext-ms-win-*` (Extension API Sets):** Optional contracts for subsystems that may be physically stripped from headless SKUs like Nano Server. When Microsoft links `KernelBase.dll` or `combase.dll` against an `ext-ms-win-*` contract, the linker generates a companion query helper—such as `IsCreateActCtxWWorkerPresent()` or `IsRegisterClassWPresent()`—and points the default Import Address Table (IAT) thunk at an internal stub that returns `0` (`FALSE`) unless `PEB->ApiSetMap` maps that extension contract to a real host DLL.

On Nano Server, `\Windows\System32\forwarders\user32.dll` and `\Windows\System32\forwarders\ole32.dll` are tiny forwarder DLLs, and `C:\Windows\System32\apisetschema.dll` intentionally maps the GUI (`ext-ms-win-rtcore-ntuser-*`) and Side-by-Side (`ext-ms-win-kernel32-sidebyside-*`) extension contracts to **zero host modules**.

### 2. Why Naively Copying DLLs from Server Core Fails (and Crashes the Container Silo)

Every experienced engineer's first instinct when hitting a missing feature on Nano Server is: *"Just copy the missing DLLs (`sxs.dll`, `user32.dll`, `apisetschema.dll`) from `mcr.microsoft.com/windows/servercore:ltsc2025`!"*

Here is why that fails at three distinct levels of the OS:

1. **Copying `sxs.dll` alone does nothing:**
   When you call `CreateActCtxW` in `KernelBase.dll`, the very first instruction block calls `IsCreateActCtxWWorkerPresent()`. That function checks whether `ext-ms-win-kernel32-sidebyside-l1-1-0.dll` resolves in `PEB->ApiSetMap`. Because Nano Server's `apisetschema.dll` has an empty host entry for that contract, `KernelBase!CreateActCtxW` immediately sets `LastError = ERROR_INVALID_FUNCTION (1)` and returns `INVALID_HANDLE_VALUE` **without ever attempting to load `sxs.dll`**. And even if you call `sxs.dll!CsrCreateActivationContext` directly, `sxs.dll` sends an ALPC message to the CSRSS (`csrss.exe`) server DLL `sxssrv.dll`, which is not loaded in Nano Server's subsystem process.
2. **Copying Server Core's `apisetschema.dll` bricks the container (`0xc0370111`):**
   If you replace Nano Server's `C:\Windows\System32\apisetschema.dll` with Server Core's `apisetschema.dll`, the Host Compute Service (`hcs::System::Start`) aborts container startup with `0xc0370111`. Why? Because Nano Server uses a lightweight headless console subsystem (`coniosrv.dll`) wired through Nano-specific API set mappings in `apisetschema.dll`. Server Core's `apisetschema.dll` redirects those console/windowing contracts to desktop CSRSS modules (`winsrv.dll` / `win32k.sys`) that do not exist in Nano Server's kernel silo, killing `csrss.exe` during boot.
3. **Copying `user32.dll` / `win32u.dll` from Server Core cannot work without `win32k.sys`:**
   Full `user32.dll` delegates window station, desktop, class registration (`NtUserRegisterClassExWOW`), window creation (`NtUserCreateWindowEx`), and message queues (`NtUserPeekMessage`, `NtUserMessageCall`) to `win32u.dll`, which executes `syscall` instructions into the Ring-0 kernel driver `win32k.sys` / `win32kfull.sys`. Nano Server runs in a headless server silo without a Win32k GUI subsystem initialized for the session.

### 3. Breakthrough #1: How We Replaced Windows SxS (`CreateActCtxW`) Using `combase.dll`'s Internal Class Table

To make Registration-Free COM (`NativeCOM.dll` + `NativeCOM.manifest`) work without `CreateActCtxW` or `regsvr32`, we examined how `combase.dll!CoCreateInstance` actually resolves a `CLSID` inside Microsoft's COM runtime.

When an application calls `CoCreateInstance(rclsid, pUnkOuter, dwClsContext, riid, ppv)`, `combase.dll` searches its catalog providers in a strict priority order:
1. **In-Process Registered Class Table (`CClassCache` / `CoRegisterClassObject`):** An in-memory table inside `combase.dll` of `IClassFactory` pointers registered by the current process.
2. **Thread Activation Context Stack (`TEB->ActivationContextStackPointer`):** The SxS manifest table populated by `CreateActCtxW` + `ActivateActCtx` (missing on Nano Server).
3. **Windows Registry (`HKCR\CLSID\{...}\InprocServer32`):** Global or per-user registry lookup populated by `regsvr32`.

Crucially, **step 1 (`CoRegisterClassObject`) runs *before* step 2 (SxS) and step 3 (Registry), and the included fixture uses `CoRegisterClassObject` from Nano Server's `combase.dll`.**

Historically, developers think of `CoRegisterClassObject` as an API for out-of-process (`CLSCTX_LOCAL_SERVER`) `.exe` servers. However, `combase.dll` fully supports registering `CLSCTX_INPROC_SERVER` with `REGCLS_MULTIPLEUSE` in the current process's class table!

Therefore, when `CreateActCtxW` fails on Nano Server with `ERROR_INVALID_FUNCTION (1)`, `AdaskoTheBeAsT.Interop.COM`'s `ActivationContext` executes a surgical user-mode replacement for SxS:

```
NativeCOM.manifest (XML)
  │
  ├─► 1. Parse <file name="NativeCOM.dll"> and <comClass clsid="{...}"/>
  │      (Hardened XmlReader: DtdProcessing.Prohibit, XmlResolver = null)
  │
  ├─► 2. Load native COM binary via LoadLibraryExW("...\NativeCOM.dll")
  │      and resolve its standard COM export: GetProcAddress("DllGetClassObject")
  │
  ├─► 3. For each CLSID in the manifest:
  │      Call DllGetClassObject(clsid, IID_IClassFactory, out IClassFactory pFactory)
  │
  ├─► 4. Register pFactory into combase.dll's in-process catalog:
  │      CoRegisterClassObject(ref clsid, pFactory, CLSCTX_INPROC_SERVER,
  │                            REGCLS_MULTIPLEUSE, out uint cookie)
  │
  ├─► 5. Caller executes standard COM activation (new MyComClass() / CoCreateInstance):
  │      combase.dll finds clsid in step #1 (in-proc table) and calls
  │      pFactory->CreateInstance(...) — 0 registry keys, 0 SxS syscalls!
  │
  └─► 6. On scope exit:
         CoRevokeClassObject(cookie) + Marshal.Release(pFactory)
```

### 4. Breakthrough #2: How We Engineered a User-Mode Win32 Window & Message-Queue Engine for COM STA

Why does COM STA initialization need window/message support that stock Nano Server omits? The exact failure code depends on the OS build and call path.

Because a Single-Threaded Apartment (STA) is, by definition in the COM specification, **a thread whose incoming cross-apartment calls are serialized through a Win32 window message queue**. When the first STA thread initializes in `combase.dll` (`InitMainThreadWnd` / `RegisterOleWndClass`), `combase.dll` calls:
- `IsRegisterClassWPresent()` (checking `ext-ms-win-rtcore-ntuser-window-ext-l1-1-0`)
- `RegisterClassExW(&wndClass)` for `"OleMainThreadWndClass"`
- `CreateWindowExW(0, L"OleMainThreadWndClass", L"OleMainThreadWndName", WS_DISABLED, ..., HWND_MESSAGE, ...)`

When another thread makes a COM call into that STA apartment, `combase.dll` posts or sends a custom Win32 message to that hidden `HWND_MESSAGE` window, and the STA thread's message loop (`PeekMessageW` / `GetMessageW` / `DispatchMessageW` / `MsgWaitForMultipleObjectsEx`) dispatches the message into `combase!ThreadWndProc`, which executes the target COM vtable method on the owning STA thread.

Notice the profound architectural insight here:
> **`combase.dll` does NOT need pixels, a monitor, GDI, DirectX, or a kernel-mode display driver (`win32k.sys`).** It only needs:
> 1. A handle table mapping synthetic `HWND` values to an owning `ThreadId`, class name, `WNDPROC` function pointer, `GWLP_USERDATA`, and declared extra window bytes. The native shim does not implement a window property bag.
> 2. A per-thread FIFO message queue (`MSG`) backed by a real Win32 manual-reset `EVENT` handle (`CreateEventW`) so `PostMessageW` / `PostThreadMessageW` can wake a sleeping `MsgWaitForMultipleObjectsEx` or `GetMessageW` call.
> 3. Synchronous same-thread dispatch (`SendMessageW` / `DispatchMessageW`) that directly invokes the registered `WNDPROC` callback (`lpfnWndProc(hwnd, msg, wParam, lParam)`).

The native C++ shim and the external C# package both provide headless window/message implementations. Their supported contracts and known deviations differ; the table above describes the native shim.

#### How the OS-level shim is installed and loaded

1. **Container build:** `install_sta_shim.exe` refuses a host with
   `System32\win32u.dll`. It preflights the payload and the `user32.dll`,
   `ole32.dll`, `gdi32.dll`, `comctl32.dll`, `shell32.dll`, `winmm.dll`, and `shlwapi.dll`
   forwarders for each selected architecture before changing system files. The
   five images that install WOW64 pass `--require-wow64` (`/require-x86` is an
   alias) and also preflight and install the eight 32-bit runtime DLLs
   (`msvbvm60.dll`, `msvcr100.dll`, `msvcp100.dll`, `atl100.dll`, `mfc100.dll`,
   `mfc100u.dll`, `msimg32.dll`, and `gdiplus.dll`) into `C:\Windows\SysWOW64`;
   x64 Kestrel does not require an x86 payload.
2. **File replacement:** the installer stages PE changes in `.new`, flushes and
   verifies them, moves the untouched original to `.orig`, and restores it if
   replacement fails. It patches API-query imports, adds missing export
   forwarders to `nanoserver_sta_shim.<ExportName>`, and redirects existing
   broken forwarders (such as `windows.storage.dll.*` in `shell32.dll`) to
   `nanoserver_sta_shim.<ExportName>`. Both the forwarder and system-directory
   copies are re-read and checked. Rewritten images lose obsolete Windows
   hotpatch-compatibility metadata, not ASLR, NX, or CFG protections. This
   prevents extra loader reservations beyond their declared `SizeOfImage`.
   Malformed debug metadata fails preflight before any system-file mutation.
   Verified backups use POSIX unlink so existing mapped views remain valid.
   Each required failure, including backup cleanup, returns nonzero.
   KnownDLLs entries for `user32`, `ole32`, `gdi32`, `SHELL32`, `gdiplus`, and `shlwapi`
   are removed only after the files have passed verification; already-absent
   values count as success. Installation is not a transaction across all files;
   a failed Docker build must not be published.
3. **Process load:** processes that load a patched forwarder also load
   `nanoserver_sta_shim.dll`. The shim redirects API-query and delay-load slots
   in `combase.dll`, `user32.dll`, `ole32.dll`, `gdi32.dll`, `oleaut32.dll`, and
   `shcore.dll`. The presence functions are `Shim_ApiSetQueryApiSetPresence` and
   `Shim_ApiSetQueryApiSetPresenceEx`, not an unconditional replacement for
   every API namespace. Cache discovery is range-checked; a captured module is
   rewritten only when its enable state changes or a previous write failed.
4. **Execution:** process-local window, class, timer and queue tables use
   `CRITICAL_SECTION` locks. Window procedures run outside the window lock,
   on the owner thread. The thread registers its own queue for FLS cleanup.
   `NanoServerStaShim_Refresh()` applies an environment-switch change;
   `NanoServerStaShim_RestoreOriginal()` restores captured slots.

Removing the KnownDLLs entries is an intentional part of loading the patched disk
copies, not a general-purpose Windows compatibility layer. Do not run this installer
on a workstation or Server Core host, or transplant Server Core's API-set schema.

### 5. Breakthrough #3: Solving the `0xc0370111` (`hcs::System::Start`) Post-DISM Servicing Race Condition in Docker Builds

If you have ever built Windows container images that install Features on Demand (`DISM /Online /Add-Capability /CapabilityName:Microsoft.NanoServer.Datacenter.WOWSupport /NoRestart`), you may have encountered a mysterious, intermittent `0xc0370111` (`ERROR_HV_COMMUNICATION` / `hcs::System::Start`) crash on a subsequent `RUN` instruction.

By inspecting `C:\Windows\Logs\CBS\CBS.log` and `C:\Windows\WinSxS\pending.xml` inside the raw Docker `windowsfilter` layers, we uncovered the exact OS-level race condition:
1. Installing `Microsoft.NanoServer.Datacenter.WOWSupport` stages `Package_for_RollupFix` and exits with code **`3010` (`ERROR_SUCCESS_REBOOT_REQUIRED`)**, leaving a **7.67 MB `C:\Windows\WinSxS\pending.xml`** and setting `ExecuteState = CbsExecuteStateResolvePending` for the next container boot.
2. When the `RUN C:\install\install_features.cmd` container exits, `TiWorker.exe` runs `Poqexec.exe` (primitive file/registry operations), and the next `RUN` instruction acts as the post-servicing "reboot".
3. However, if that next `RUN` instruction is a fast check (such as `RUN if exist C:\Windows\System32\inetsrv\appcmd.exe (echo IIS installed)`), `cmd.exe` exits in **under 10 milliseconds** and Docker immediately initiates container shutdown (`PRESHUTDOWN`) **while `TrustedInstaller` is still booting to resolve `pending.xml`** (`IAdvancedInstallerAwareStore_ResolvePendingTransactions`).
4. Inside `CBS.log`, `TrustedInstaller` logs:
   - `Startup: A system shutdown was initiated while waiting for startup to complete`
   - `Begin executing advanced installer phase 31 ... Installer name: 'Mof'`
   - `Waiting for IsWinMgmtServiceReady to be ready`
5. Because the Service Control Manager (`services.exe`) is already shutting down the container, `Winmgmt` (WMI) can never start, `TiWorker.exe` hangs waiting for `IsWinMgmtServiceReady` until the shutdown timeout expires, and Docker commits a **half-serviced, corrupted OS layer** (before Phase 38 finishes servicing `Microsoft-Windows-LSA` and `Microsoft-Windows-Wininit`). Every subsequent `RUN` step on top of that layer then crashes during boot with `0xc0370111`!

**The Deterministic Fix:**
In every Dockerfile that installs Features on Demand, the `RUN` instruction immediately following `install_features.cmd` / `install_capabilities.cmd` executes:
```dockerfile
RUN DISM /Online /Get-Capabilities >nul `
    && (net stop TrustedInstaller >nul 2>&1 & del /F /Q C:\Windows\Logs\CBS\*.log C:\Windows\Logs\DISM\*.log >nul 2>&1) `
    && (if exist C:\Windows\WinSxS\pending.xml (echo CBS pending.xml still present && exit /b 1))
```
Opening a CBS session via `DISM /Online /Get-Capabilities` while the container is **running normally (prior to shutdown)** allows `Winmgmt` and `TrustedInstaller` to start cleanly and synchronously complete all 115 pending advanced installer operations, delete `pending.xml`, and clean up the ~98 MB `CBS.log`/`DISM.log` files before the `RUN` step exits—eliminating the `0xc0370111` race condition and reducing image layer disk usage by over **1.2 GB**.

### 6. Breakthrough #4: Running Legacy 32-Bit Visual Basic 6 (`msvbvm60.dll`) ActiveX/COM Libraries & Registration-Free TypeLib Redirection

In industrial engineering (HVAC, thermodynamics, fluid mechanics, acoustics, and structural pricing), many mission-critical OEM calculation engines were compiled as **32-bit Visual Basic 6 (`VB6`) ActiveX/COM in-process DLLs**. Even when compiled as headless calculation components (*Unattended Execution* / *Retained in Memory*, with zero forms or visible controls), a VB6 ActiveX DLL is not a simple C DLL—it is a metadata-driven COM server hosted inside Microsoft's 32-bit Visual Basic 6 Virtual Machine (**`msvbvm60.dll`**).

#### What a 32-Bit Visual Basic 6 ActiveX/COM Library Actually Uses Under the Hood

When a .NET worker thread loads and invokes a 32-bit VB6 ActiveX/COM DLL, five distinct OS layers participate:

1. **The VB6 Virtual Machine (`msvbvm60.dll`) & Entry-Point Thunks (`ThunRTMain` / `VBDllGetClassObject`):**
   - A VB6 ActiveX DLL imports `msvbvm60.dll` (specifically `ThunRTMain`, `DllFunctionCall`, `__vba*` string/array/variant/error helpers, and `VBDllGetClassObject`).
   - Its exported `DllGetClassObject` stub passes the compiled VB6 project header (`VBHeader` / `LPPROJECTINFO`) into `msvbvm60!VBDllGetClassObject`.
2. **Legacy Win32 Static PE Imports (`user32.dll`, `gdi32.dll`, `ole32.dll`, `oleaut32.dll`, `advapi32.dll`):**
   - Because `msvbvm60.dll` is a monolithic runtime designed in 1998 to support both GUI Forms and headless ActiveX servers in a single binary, its PE Import Address Table (`IMAGE_DIRECTORY_ENTRY_IMPORT`) statically binds to **Dynamic Data Exchange (`DDE`)** functions in `user32.dll`, legacy **GDI region/bitmap/palette/font** functions in `gdi32.dll`, and **OLE 1.0 compatibility / link** functions in `ole32.dll`.
3. **Unconditional GDI & Screen Metric Probing During Runtime Initialization:**
   - Before `VBDllGetClassObject` constructs a single `IClassFactory`, `msvbvm60.dll` initializes its thread/runtime environment (`InitRuntime` / `Ruby` subsystem).
   - Even for a headless calculation DLL, `msvbvm60.dll` calls `GetDC(NULL)`, `GetDeviceCaps(hdc, LOGPIXELSX)` and `GetDeviceCaps(hdc, LOGPIXELSY)` (to compute twips-per-pixel ratios, `1440 / DPI`, which cannot divide by zero), `GetStockObject(DEFAULT_GUI_FONT)` / `GetStockObject(SYSTEM_FONT)`, `GetSystemMetrics`, and `GetSysColorBrush`.
4. **ANSI STA Window Classes, Hidden Owner Windows & Clipboard Formats:**
   - Because VB6 was built in the ANSI Win9x/NT4 era, `msvbvm60.dll` uses **ANSI (`*A`)** windowing APIs rather than Unicode (`*W`) APIs.
   - During STA initialization, `msvbvm60.dll` calls `RegisterClipboardFormatA`, registers internal ANSI window classes (`RegisterClassA` / `RegisterClassExA` for `"VBBubbleRT6"`, `"VBFocusRT6"`, and `"IDEOwner"`), and creates hidden STA owner windows via `CreateWindowExA` to manage apartment lifetime and internal notifications (`SendMessageA`, `PeekMessageA`, `DispatchMessageA`).
5. **Dual-Interface / `IDispatch` Type-Library Marshaling (`oleaut32!LoadRegTypeLib` & Embedded `TYPELIB` Resources):**
   - Every VB6 ActiveX DLL embeds a compiled COM Type Library (`TYPELIB` resource `#1`) inside its PE `.rsrc` section describing its coclasses, `_ClassName` dual interfaces (`IID_*`), dispids, and user-defined `enum` / `struct` types.
   - When caller code (or internal VB6 cross-class calls via `__vbaObjSet` / `IDispatch::Invoke` / `ITypeInfo`) invokes methods or properties on a VB6 object, `msvbvm60.dll` and `oleaut32.dll` look up the interface metadata by calling `oleaut32!LoadRegTypeLib(rguidLibId, wVerMajor, wVerMinor, lcid, &pTypeLib)`.

#### The 5-Stage Engineering Process for Discovering & Filling Nano Server OS Gaps

Bringing a legacy 32-bit VB6 ActiveX/COM library onto Windows Nano Server 2025 without `regsvr32`, `msiexec`, or a GUI subsystem required systematically diagnosing and solving five sequential failure modes. This same 5-stage methodology applies whenever you port a new class of native or COM binary to Nano Server:

```
┌───────────────────────────────────────────────────────────────────────────────────┐
│ Stage 1: Static PE Dependency & Export Table Audit (dumpbin / PE Import Walk)     │
│   • Target DLL requires msvbvm60.dll (not shipped in Nano Server WOWSupport)      │
│   • msvbvm60.dll imports 35 symbols missing from SysWOW64\forwarders\*.dll        │
├─────────────────────────────────────────┬─────────────────────────────────────────┤
│ Stage 2: Forwarder PE Export Rebuilding │ Stage 3: Runtime Init Failure Diagnosis │
│   • install_sta_shim.exe injects 16     │   • DllGetClassObject returns E_FAIL    │
│     user32 DDE, 14 gdi32, and 5 ole32   │     (0x80004005) during msvbvm60 init   │
│     forwarders -> nanoserver_sta_shim   │   • Trace shows unmapped gdi32 & ANSI   │
│   • ntdll!LdrpSnapModule succeeds       │     user32 delay-loaded API sets        │
├─────────────────────────────────────────┴─────────────────────────────────────────┤
│ Stage 4: Headless 96-DPI GDI & ANSI STA Windowing (nanoserver_sta_shim.dll)       │
│   • Hook gdi32.dll delay-load tables (ext-ms-win-rtcore-gdi-*, ext-ms-win-gdi-*)  │
│   • Provide 96-DPI GetDeviceCaps, stock objects, and full *A window/message APIs  │
│   • CoCreateInstance & VB6 Class_Initialize succeed with S_OK!                    │
├───────────────────────────────────────────────────────────────────────────────────┤
│ Stage 5: Registration-Free Embedded TypeLib Redirection (0x8002801D Fix)          │
│   • Method call returns TYPE_E_LIBNOTREGISTERED (0x8002801D) in LoadRegTypeLib    │
│   • Hook oleaut32.dll delay-load slot SxsOleAut32RedirectTypeLibrary              │
│   • Scan loaded modules via LoadTypeLibEx(REGKIND_NONE) -> 200 OK in container!   │
└───────────────────────────────────────────────────────────────────────────────────┘
```

1. **Stage 1 — Static PE Import & Transitive Dependency Audit (`ERROR_MOD_NOT_FOUND 126` & `ERROR_PROC_NOT_FOUND 127`):**
   - **Symptom:** Calling `LoadLibraryExW` on the 32-bit ActiveX DLL inside Nano Server initially fails with Win32 error `126` (`ERROR_MOD_NOT_FOUND`) because `Microsoft.NanoServer.Datacenter.WOWSupport` does not include `C:\Windows\SysWOW64\msvbvm60.dll`. After placing `msvbvm60.dll` in `SysWOW64`, `LoadLibraryExW` fails with Win32 error `127` (`ERROR_PROC_NOT_FOUND`).
   - **Diagnosis:** Walking the PE import directory (`IMAGE_DIRECTORY_ENTRY_IMPORT`) of `msvbvm60.dll` against every DLL in Nano Server's `C:\Windows\SysWOW64` and `C:\Windows\SysWOW64\forwarders` reveals exactly **35 missing static exports**:
     - **16 `user32.dll` DDE functions:** `DdeAccessData`, `DdeClientTransaction`, `DdeCmpStringHandles`, `DdeConnect`, `DdeCreateDataHandle`, `DdeCreateStringHandleA`, `DdeDisconnect`, `DdeFreeDataHandle`, `DdeFreeStringHandle`, `DdeGetData`, `DdeGetLastError`, `DdeInitializeA`, `DdeNameService`, `DdePostAdvise`, `DdeSetUserHandle`, `DdeUninitialize`.
     - **14 `gdi32.dll` functions:** `CreateBitmapIndirect`, `CreateDiscardableBitmap`, `CreateEllipticRgnIndirect`, `CreateHalftonePalette`, `CreatePolygonRgn`, `EnumFontsA`, `GetBrushOrgEx`, `GetNearestColor`, `GetTextExtentPointA`, `PtInRegion`, `RoundRect`, `SetBrushOrgEx`, `SetWindowOrgEx`, `UnrealizeObject`.
     - **5 `ole32.dll` OLE1/link functions:** `CoIsOle1Class`, `OleConvertIStorageToOLESTREAM`, `OleConvertOLESTREAMToIStorage`, `OleCreateLink`, `OleDoAutoConvert`.
2. **Stage 2 — Rebuilding Forwarder PE Export Tables (`install_sta_shim.exe`):**
   - **Solution:** Even though a headless calculation library never opens a DDE conversation or an OLE 1.0 link, the Windows PE loader (`ntdll!LdrpSnapModule`) refuses to map `msvbvm60.dll` unless every symbol in its static import table exists in the target DLL's export directory.
   - We extended `install_sta_shim.exe` (`kUser32Exports`, `kGdi32Exports`, `kOle32Exports`) to rebuild the `.edata` export tables of `user32.dll`, `gdi32.dll`, and `ole32.dll` in both `System32\forwarders` and `SysWOW64\forwarders`, forwarding all 35 symbols to `nanoserver_sta_shim.<SymbolName>` (and copying `msvbvm60.dll` into `C:\Windows\SysWOW64\msvbvm60.dll`).
3. **Stage 3 — Diagnosing Hidden Runtime Initialization (`DllGetClassObject` $\rightarrow$ `0x80004005 E_FAIL`):**
   - **Symptom:** With the static imports satisfied, `LoadLibraryExW` and `GetProcAddress("DllGetClassObject")` succeed, but invoking `DllGetClassObject(clsid, IID_IClassFactory, &pFactory)` returns **`0x80004005` (`E_FAIL`)** (or raises VB6 runtime error `429: ActiveX component can't create object`).
   - **Diagnosis:** Tracing `msvbvm60!VBDllGetClassObject` reveals that `msvbvm60.dll` initializes its desktop/GDI state and hidden STA window classes on first entry:
     1. It calls `user32!GetDC(NULL)` and `gdi32!GetDeviceCaps(hdc, LOGPIXELSX / LOGPIXELSY)`. On stock Nano Server, `gdi32.dll` delay-loads `ext-ms-win-gdi-devcaps-l1-1-0.dll` and `ext-ms-win-rtcore-gdi-devcaps-l1-1-0.dll`, which are unmapped in `apisetschema.dll`, returning `0` DPI and causing `msvbvm60.dll` to fail its display-metric check.
     2. It calls `gdi32!GetStockObject`, `user32!GetSystemMetrics`, and `user32!GetSysColorBrush`.
     3. It calls `user32!RegisterClipboardFormatA`, `user32!RegisterClassA` (`"VBBubbleRT6"`, `"VBFocusRT6"`, `"IDEOwner"`), and `user32!CreateWindowExA`. Because our `v1.3.0` shim only hooked Unicode (`*W`) windowing APIs and did not hook `gdi32.dll`'s delay-load descriptors, `RegisterClassA` and `GetDeviceCaps` fell through to Nano Server's unmapped extension stubs and returned `0`.
4. **Stage 4 — Hooking `gdi32.dll` & Implementing Headless 96-DPI GDI + Full ANSI (`*A`) Windowing (Including Multi-STA `"VBBubble"` Initialization):**
   - **Solution:** We expanded `nanoserver_sta_shim.dll` in three ways:
     - **GDI Delay-Load Hooking & 96-DPI Headless Device Contexts:** Added `"ext-ms-win-rtcore-gdi-"` and `"ext-ms-win-gdi-"` to `kShimmedPrefixes`, registered `gdi32.dll` in `RefreshHooksLocked()` / `OnDllNotification()`, and implemented headless GDI shims (`GetDC`, `ReleaseDC`, `CreateCompatibleDC`, `DeleteDC`, `GetDeviceCaps` returning `LOGPIXELSX = 96`, `LOGPIXELSY = 96`, `HORZRES = 1920`, `VERTRES = 1080`, `BITSPIXEL = 32`, `PLANES = 1`, `GetStockObject`, `SelectObject`, `DeleteObject`, `GetObjectA/W`, `GetTextMetricsA/W`, `CreateFontIndirectA/W`, `GetSystemMetrics`, and `GetSysColorBrush`).
     - **Full ANSI (`*A`) Windowing & Clipboard Bridge:** Implemented `RegisterClassA`, `RegisterClassExA`, `UnregisterClassA`, `GetClassInfo[Ex]A`, `GetClassNameA`, `Get/SetClassLongA`, `CreateWindowExA`, `DefWindowProcA`, `CallWindowProcA`, `Get/SetWindowLong[Ptr]A`, `PeekMessageA`, `GetMessageA`, `DispatchMessageA`, `PostMessageA`, `PostThreadMessageA`, `SendMessageA`, `RegisterClipboardFormatA`, and `GetClipboardFormatNameA` with UTF-8/ACP conversion into the existing thread-safe user-mode STA window and message-queue engine.
     - **Multi-STA-Thread `"VBBubble"` `GetClassInfoExA` Quirks Compatibility:** When a process initializes a *second* STA worker thread (`Thread 2+` in a multi-worker STA pool), `msvbvm60.dll` (`0x6602D84D..0x6602D867`) checks whether the `"VBBubble"` window class is already registered in the process by calling `GetClassInfoExA(hInst, "VBBubble", &wc)` with an **uninitialized stack `WNDCLASSEXA` struct** (`wc.cbSize` is never set by `msvbvm60.dll` before the call). Disassembly of real Windows `SysWOW64\user32.dll` (`GetClassInfoExW` at `0x100306D0` and `GetClassInfoExA` at `0x100B8E20`) confirms that Windows does **not** validate `lpwcx->cbSize` on input. Removing the `output->cbSize != sizeof(WNDCLASSEX)` check in `Shim_GetClassInfoExW` and `Shim_GetClassInfoExA` prevents `msvbvm60.dll` on STA Worker 2+ from falsely concluding `"VBBubble"` is unregistered, calling `RegisterClassExA("VBBubble")`, hitting `ERROR_CLASS_ALREADY_EXISTS`, and aborting `CoCreateInstance` with `0x8007000E (E_OUTOFMEMORY)`.
   - With Stages 1–4 in place, `DllGetClassObject`, `CoRegisterClassObject`, and `CoCreateInstance` succeed with **`S_OK (0x00000000)`** across both single-worker and 10-worker concurrent STA pools!
5. **Stage 5 — Solving Registration-Free `IDispatch` / Dual-Interface TypeLib Resolution (`0x8002801D TYPE_E_LIBNOTREGISTERED`):**
   - **Symptom:** After `CoCreateInstance` creates the VB6 COM instance, invoking a calculation method or property setter (or performing an internal VB6 interface cast) fails with **`0x8002801D` (`TYPE_E_LIBNOTREGISTERED` — *Library not registered*)**.
   - **Diagnosis:** Disassembling `oleaut32.dll!LoadRegTypeLib` shows how Windows resolves a COM Type Library (`LIBID`):
     1. First, `oleaut32!LoadRegTypeLib` checks `IsSxsOleAut32RedirectTypeLibraryPresent()` and calls the delay-loaded extension API `ext-ms-win-sxs-oleautomation-l1-1-0.dll!SxsOleAut32RedirectTypeLibrary(rguid, wVerMajor, wVerMinor, lcid, &pTypeLib)` so SxS registration-free COM can intercept the lookup.
     2. Only if `SxsOleAut32RedirectTypeLibrary` is absent or returns `TYPE_E_LIBNOTREGISTERED` does `oleaut32.dll` query `HKEY_CLASSES_ROOT\TypeLib\{LIBID}` in the Windows Registry.
     - On Nano Server, `ext-ms-win-sxs-oleautomation-l1-1-0.dll` is unmapped in `apisetschema.dll`, so `oleaut32.dll` skips step 1 and queries `HKCR\TypeLib`, which is empty in a registration-free deployment!
   - **The Surgical User-Mode Fix (`Shim_SxsOleAut32RedirectTypeLibrary`):**
     - We added `"ext-ms-win-sxs-oleautomation-l1-"` to `kShimmedPrefixes`, hooked `oleaut32.dll` in `RefreshHooksLocked()` / `OnDllNotification()`, and implemented `Shim_SxsOleAut32RedirectTypeLibrary`:
     - When `oleaut32!LoadRegTypeLib` asks for `rguid` (`LIBID`), `Shim_SxsOleAut32RedirectTypeLibrary` enumerates the loaded modules in the current process (`K32EnumProcessModules`), calls `oleaut32!LoadTypeLibEx(modulePath, REGKIND_NONE, &pCandidate)` on each module that carries an embedded `TYPELIB` PE resource, compares `pCandidate->GetLibAttr(&pAttr)->guid` against the requested `rguid`, and returns the matching `ITypeLib*` directly in memory!
     - Because `REGKIND_NONE` parses the embedded `TYPELIB` resource straight from the mapped PE image without writing to the registry, **every VB6 dual-interface method call, property access, user-defined struct/enum, and internal `ITypeInfo` lookup succeeds with `S_OK` at full native speed—with zero `regsvr32` or `HKCR\TypeLib` registry state.**

### 7. Breakthrough #5: Running Legacy 32-Bit Visual C++ 10.0 / MFC (`mfc100u.dll`) & GDI+ (`gdiplus.dll`) Calculation Libraries & Redirecting Broken `shell32.dll` Forwarders

Another major class of OEM engineering and HVAC calculation engines (such as multi-DLL heat exchanger calculation suites) is compiled with **32-bit Visual C++ 10.0 (`VS 2010`) and dynamically linked against the Unicode Microsoft Foundation Classes (`mfc100u.dll` / `mfc100.dll`), ATL (`atl100.dll`), the VC++ 10.0 CRT (`msvcr100.dll` / `msvcp100.dll`), and GDI+ (`gdiplus.dll`)**.

Even when these DLLs expose plain `__stdcall` C entry points and perform purely numerical thermodynamic and pricing calculations, loading `mfc100u.dll` and `gdiplus.dll` inside Windows Nano Server 2025 hits three distinct OS-loader roadblocks:

1. **Missing 32-Bit VC++ 10.0, MFC 10.0, `msimg32.dll` & `gdiplus.dll` Runtimes in `SysWOW64` (Provisioned in Stage 1 of Multi-Stage Docker Builds):**
   - Nano Server's `Microsoft.NanoServer.Datacenter.WOWSupport` package does not include the Visual C++ 2010 redistributable (`msvcr100.dll`, `msvcp100.dll`, `atl100.dll`, `mfc100.dll`, `mfc100u.dll`), `msimg32.dll` (statically imported by `mfc100u.dll` for `AlphaBlend` / `TransparentBlt` / `GradientFill`), or `gdiplus.dll` (statically imported by native calculation DLLs and delay-loaded by `mfc100u.dll`).
   - Rather than committing Microsoft redistributable DLLs into the Git repository, all five WoW64 Dockerfiles harvest these 8 32-bit DLLs into `C:\wow64_runtimes\` during Stage 1 (`FROM mcr.microsoft.com/dotnet/sdk:10.0-windowsservercore-ltsc2025 AS installer`):
     - `msvbvm60.dll` (`6.00.9848`) is downloaded directly from the Microsoft Symbol Server (`https://msdl.microsoft.com/download/symbols/msvbvm60.dll/5EA8E7BC15d000/msvbvm60.dll`).
     - `msvcr100.dll`, `msvcp100.dll`, `atl100.dll`, `mfc100.dll`, and `mfc100u.dll` (`10.0.40219.325`) are installed in the `installer` stage from the official Microsoft Visual C++ 2010 SP1 MFC Security Update redistributable (`KB2565063`, `vcredist_x86.exe /q /norestart`) and copied from `C:\Windows\SysWOW64\`.
     - `msimg32.dll` and `gdiplus.dll` are copied from the `windowsservercore-ltsc2025` `installer` image (`C:\Windows\SysWOW64\msimg32.dll` and `C:\Windows\WinSxS\x86_microsoft.windows.gdiplus_6595b64144ccf1df_1.1.*\GdiPlus.dll`).
   - Stage 2 copies `C:\wow64_runtimes\` into `C:\install\sta-shim\` via `COPY --from=installer`, and `install_sta_shim.exe --require-wow64` preflights (`IMAGE_FILE_MACHINE_I386`) and installs all 8 DLLs into `C:\Windows\SysWOW64` while removing `gdiplus` from `KnownDLLs` so the 32-bit `SysWOW64\gdiplus.dll` loads cleanly from disk.
2. **41 Missing Static PE Exports Across `gdi32.dll` and `user32.dll` (+ 2 Delay-Loaded Print/Audio Stubs):**
   - `mfc100u.dll` (over 4.4 MB of framework code) and `gdiplus.dll` statically import **40 GDI path, world-transform, metafile, region, and palette functions** from `gdi32.dll` (`AbortPath`, `AngleArc`, `ArcTo`, `Chord`, `CombineTransform`, `CopyMetaFileW`, `CreateEllipticRgn`, `DrawEscape`, `EnumEnhMetaFile`, `ExtFloodFill`, `FlattenPath`, `FrameRgn`, `GdiComment`, `GetArcDirection`, `GetBoundsRect`, `GetDCDpiScaleValue`, `GetGraphicsMode`, `GetMiterLimit`, `GetPath`, `GetPolyFillMode`, `GetStretchBltMode`, `GetSystemPaletteUse`, `IsValidEnhMetaRecordOffExt`, `ModifyWorldTransform`, `OffsetClipRgn`, `PlayEnhMetaFileRecord`, `PlayMetaFileRecord`, `PolyBezier`, `PolyDraw`, `PolyPolygon`, `PolyPolyline`, `PolylineTo`, `PtVisible`, `ResizePalette`, `ScaleRgn`, `SetArcDirection`, `SetBitmapBits`, `SetColorAdjustment`, `SetMapperFlags`, `SetMiterLimit`, `SetPaletteEntries`, `SetTextJustification`) plus `MapVirtualKeyExA` from `user32.dll`, and delay-load `winspool.drv!GetJobA` and `winmm.dll!PlaySoundA`.
   - `install_sta_shim.exe` and `nanoserver_sta_shim.dll` now export and forward all 43 symbols so `ntdll!LdrpSnapModule` snaps every static import of `mfc100u.dll`, `mfc100.dll`, and `gdiplus.dll`.
3. **Dangling PE Forwarders Inside Nano Server's `shell32.dll` (`windows.storage.dll.*`):**
   - Unlike `gdi32.dll` or `user32.dll` where missing symbols were simply omitted from `.edata`, Nano Server's `C:\Windows\SysWOW64\forwarders\shell32.dll` (and `System32\forwarders\shell32.dll`) **already contains** export entries for `SHGetPathFromIDListW`, `DragQueryFileW`, and `SHGetSpecialFolderLocation`—imported statically by `mfc100u.dll`.
   - However, those three export table entries are **PE forwarder strings** pointing to `windows.storage.dll.SHGetPathFromIDListW`, `windows.storage.dll.DragQueryFileW`, and `windows.storage.dll.SHGetSpecialFolderLocation`. Because `windows.storage.dll` is a desktop shell binary that does not exist on Nano Server, `ntdll!LdrpSnapModule` follows the forwarder string during `LoadLibraryExW("mfc100u.dll")` and aborts module loading with `ERROR_MOD_NOT_FOUND (126)` / `ERROR_PROC_NOT_FOUND (127)`!
   - **How `install_sta_shim.exe` Fixes Broken Forwarders:** We enhanced `PatchPeFileExports` and `VerifyPatchedPe` in `install_sta_shim.cpp` (`IsBrokenForwarderTarget`) so that when a required export already exists in a system forwarder DLL as a forwarder targeting a missing desktop DLL (`windows.storage.dll.*`), the export-table rebuilder **redirects that existing export entry in-place** to `nanoserver_sta_shim.<ExportName>` and removes `SHELL32` from `KnownDLLs`.

### 8. Breakthrough #6: Running Legacy 32-Bit Embarcadero / Borland Delphi VCL Calculation DLLs (`FlatSB`, Headless Primary Monitor & Per-Monitor DPI)

Many industrial fan, pump, and heat-exchanger selection engines are compiled with **32-bit Embarcadero / Borland Delphi** and link the **Visual Component Library (`System.Classes`, `Vcl.Forms`, `Vcl.Controls`, `Vcl.Graphics`, `Winapi.FlatSB`, `Winapi.MMSystem`)**—often encapsulating their database/curve engine inside a hidden `TDataModule` or `TForm` subclass (`TCustomForm`).

Running these Delphi VCL DLLs inside Windows Nano Server 2025 exposed two distinct failure layers:

1. **22 Missing Static & Delay-Loaded VCL PE Exports (`gdi32.dll`, `user32.dll`, `ole32.dll`, `comctl32.dll`, `winmm.dll`):**
   - Delphi's `Vcl.Graphics`, `Vcl.Controls`, `Winapi.FlatSB`, and `Winapi.MMSystem` units statically import or `GetProcAddress`-probe:
     - **`gdi32.dll` (4 exports):** `CopyEnhMetaFileW`, `GetEnhMetaFileDescriptionA`, `GetEnhMetaFileDescriptionW`, `GetTextCharacterExtra`.
     - **`user32.dll` (3 exports):** `LoadCursorFromFileA`, `LoadCursorFromFileW`, `SetGestureConfig`.
     - **`ole32.dll` (1 export):** `IsEqualGUID`.
     - **`comctl32.dll` (12 Flat Scroll Bar exports):** `InitializeFlatSB`, `UninitializeFlatSB`, `FlatSB_EnableScrollBar`, `FlatSB_ShowScrollBar`, `FlatSB_GetScrollRange`, `FlatSB_GetScrollInfo`, `FlatSB_GetScrollPos`, `FlatSB_GetScrollProp`, `FlatSB_SetScrollPos`, `FlatSB_SetScrollInfo`, `FlatSB_SetScrollRange`, `FlatSB_SetScrollProp`.
     - **`winmm.dll` (2 exports):** `sndPlaySoundA`, `sndPlaySoundW` (alongside `PlaySoundA`).
   - We added all 22 exports to `nanoserver_sta_shim.dll` and `install_sta_shim.exe` and extended `install_sta_shim.exe` to preflight, patch, and verify `winmm.dll` in `System32\forwarders` and `SysWOW64\forwarders` (copying the patched forwarder to `System32\winmm.dll` and `SysWOW64\winmm.dll`).
2. **Headless Primary Monitor & Per-Monitor 96-DPI Shims (`0xC0000094 STATUS_INTEGER_DIVIDE_BY_ZERO` Fix):**
   - When a Delphi VCL library initializes `Application` / `Screen` (`TScreen.GetMonitors`) or instantiates a `TCustomForm` subclass, VCL calls `user32!EnumDisplayMonitors`, `MonitorFromWindow`, `MonitorFromPoint`, `GetMonitorInfoW`, `GetSystemMetricsForDpi`, and `SHCore.dll!GetDpiForMonitor` (which delay-loads `ext-ms-win-rtcore-ntuser-dpi-l1-1-0.dll!GetDpiForMonitorInternal` and `ext-ms-win-rtcore-ntuser-sysparams-l1-1-0.dll!MonitorFromWindow`).
   - On stock Nano Server, `EnumDisplayMonitors` yields zero monitors (`Screen.Monitors.Count == 0`) and `GetDpiForMonitor` leaves `FCurrentPPI = 0`. When `TCustomForm.ReadState` / `ScaleForPPI` computes `MulDiv(..., FCurrentPPI)` via signed integer division (`idiv ecx`), `ECX == 0` triggers a fatal hardware exception **`0xC0000094` (`STATUS_INTEGER_DIVIDE_BY_ZERO`)**.
   - **Solution:** `nanoserver_sta_shim.dll` now implements 11 display-monitor and DPI exports providing a synthetic `1024x768` primary monitor (`HMONITOR = 0x00010001`, work area `1024x746`, device `"\\.\DISPLAY1"`, `MONITORINFOF_PRIMARY`) across `EnumDisplayMonitors`, `MonitorFromPoint`, `MonitorFromRect`, `MonitorFromWindow`, `GetMonitorInfoW`, and `GetMonitorInfoA`, returns `96x96` DPI from `GetSystemMetricsForDpi`, `GetDpiForMonitor`, `GetDpiForMonitorInternal`, `GetDpiForSystem`, and `GetDpiForWindow`, and hooks `SHCore.dll`'s delay-load tables automatically when `SHCore.dll` loads.

---

## Security boundaries and compatibility qualifications

The native shim runs inside the application process. That avoids implementing a
desktop GUI subsystem, but it does not make arbitrary native code safe. The shim
shares the process's permissions and address space; a memory-safety bug can still
compromise the process.

- Synthetic windows and message queues are process-local. They are not a security
  boundary between components in the same process.
- Hook writes are serialized and restore the original protection. The support
  table above describes the temporary writable-page behavior; no blanket W^X
  compliance is claimed.
- The native build enables Control Flow Guard (`/guard:cf`). This does not prove
  memory safety or replace security testing.
- The installer modifies container system DLLs and KnownDLLs. Its host check is a
  guard, not a sandbox. Build only in disposable Nano Server containers and do
  not publish a layer after any installer or servicing failure.
- The manifest fallback belongs to the external managed package. It handles
  in-process COM `<file>` / `<comClass>` activation, not full SxS assembly binding,
  and registers factories process-wide rather than using per-thread activation
  contexts. Validate applications that load competing implementations of one CLSID.
- Base image tags still float, and downloaded runtime/ANCM payloads do not yet
  have a pinned hash manifest. The roundtable lists this as separate R21
  hardening work, not a completed security guarantee.


