param(
    [Parameter(Mandatory = $true)]
    [ValidateSet('x64', 'x86')]
    [string]$Arch,
    [Parameter(Mandatory = $true)]
    [string]$OutputDir
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$srcRoot = 'C:\Windows\Microsoft.NET'
$keepFw  = if ($Arch -eq 'x64') { 'Framework64' } else { 'Framework' }
$keepGac = if ($Arch -eq 'x64') { 'GAC_64' } else { 'GAC_32' }

# Server Core OS management / PowerShell / ServerManager / desktop GUI / unused build assemblies to drop.
# Keeps WindowsBase (System.IO.Packaging / OpenXML), System.Drawing, Accessibility,
# Microsoft.Build.{Framework,Utilities.v4.0,Tasks.v4.0} (required by System.Web.Compilation),
# System.Data.Services.Design, and System.Drawing.Design.
$dropGacPatterns = @(
    # Server Core OS management, PowerShell 5.1, ServerManager, Snap-Ins, Cmdlets
    'AuditPolicyGPManagedStubs.Interop',
    'IpamApi*',
    'Microsoft.ADRoles.*',
    'Microsoft.ApplicationId.*',
    'Microsoft.BackgroundIntelligentTransfer.Management*',
    'Microsoft.BestPractices*',
    'Microsoft.CertificateServices.*',
    'Microsoft.ConfigCI.*',
    'Microsoft.DirectoryServices.Deployment.*',
    'Microsoft.DirectoryServices.Instrumentation',
    'Microsoft.DirectoryServices.ServerManager*',
    'Microsoft.Dtc.PowerShell*',
    'Microsoft.FederationServices.*',
    'Microsoft.GroupPolicy.*',
    'Microsoft.IdentityServer.*',
    'Microsoft.IIS.PowerShell.*',
    'Microsoft.InternationalSettings.Commands',
    'Microsoft.iSCSI.*',
    'Microsoft.KeyDistributionService.*',
    'Microsoft.LightweightDirectoryServices.*',
    'Microsoft.Management.Infrastructure*',
    'Microsoft.Management.UI*',
    'Microsoft.PowerShell.*',
    'Microsoft.RemoteDesktopServices.*',
    'Microsoft.RightsManagementServices.*',
    'Microsoft.SecureBoot.*',
    'Microsoft.Security.ApplicationId.*',
    'Microsoft.Security.Powershell.*',
    'Microsoft.Storage.Vds*',
    'Microsoft.UpdateServices.*',
    'Microsoft.Windows.Appx.*',
    'Microsoft.Windows.DeploymentServices.*',
    'Microsoft.Windows.DeviceHealthAttestation.*',
    'Microsoft.Windows.Dns*',
    'Microsoft.Windows.DSC.*',
    'Microsoft.Windows.FileServer.*',
    'Microsoft.Windows.HostGuardianService.*',
    'Microsoft.Windows.ServerManager.*',
    'Microsoft.Windows.Ual',
    'Microsoft.Windows.VolumeActivation.*',
    'Microsoft.WindowsAuthenticationProtocols.*',
    'Microsoft.WSMan.*',
    'Policy.1.0.Microsoft.PowerShell.*',
    'Policy.1.0.System.Management.Automation',
    'Policy.3.0.Microsoft.BackgroundIntelligentTransfer.Management',
    'SecurityAuditPoliciesSnapIn*',
    'SrpUxSnapIn*',
    'System.Management.Automation*',

    # WPF / Desktop UI / Speech / Printing / UIAutomation (keep WindowsBase!)
    'Presentation*',
    'ReachFramework',
    'System.Printing',
    'System.Speech',
    'System.Windows.Controls.Ribbon',
    'System.Windows.Input.Manipulations',
    'System.Windows.Presentation',
    'UIAutomation*',
    'WindowsFormsIntegration',
    'System.Activities.Presentation',
    'System.Activities.Core.Presentation',

    # WinForms / Visual Studio Designers / ClickOnce (keep System.Drawing, Accessibility, System.Data.Services.Design, System.Drawing.Design!)
    'dfsvc',
    'System.Deployment',
    'System.Design',
    'System.Web.DataVisualization.Design',
    'System.Web.DynamicData.Design',
    'System.Web.Entity.Design',
    'System.Web.Extensions.Design',
    'System.Data.Entity.Design',
    'System.Windows.Forms*',

    # Standalone MSBuild engine & build tasks not referenced by System.Web
    'MSBuild',
    'Microsoft.Build',
    'Microsoft.Build.Conversion.v4.0',
    'Microsoft.Build.Engine',
    'Microsoft.Activities.Build',
    'XamlBuildTask',
    'XsdBuildTask'
)

function Should-DropName([string]$Name) {
    foreach ($pat in $dropGacPatterns) {
        if ($Name -like $pat) { return $true }
    }
    return $false
}

New-Item -ItemType Directory -Path "$OutputDir\$keepFw\v4.0.30319" -Force | Out-Null
New-Item -ItemType Directory -Path "$OutputDir\assembly\$keepGac" -Force | Out-Null
New-Item -ItemType Directory -Path "$OutputDir\assembly\GAC_MSIL" -Force | Out-Null

# Copy selected Framework(64)\v4.0.30319 excluding heavy/unused subdirectories
$dropFwDirs = @('NativeImages', 'WPF', 'ASP.NETWebAdminFiles', 'MSBuild', 'SQL', 'SetupCache', 'Temporary ASP.NET Files')
$dropFwFiles = @(
    'System.Windows.Forms.dll', 'System.Windows.Forms.DataVisualization.dll', 'System.Windows.Forms.DataVisualization.Design.dll',
    'System.Design.dll', 'System.Deployment.dll',
    'System.Activities.Presentation.dll', 'System.Activities.Core.Presentation.dll',
    'System.Data.Entity.Design.dll',
    'System.Web.DataVisualization.Design.dll', 'System.Web.DynamicData.Design.dll', 'System.Web.Entity.Design.dll', 'System.Web.Extensions.Design.dll',
    'Microsoft.Build.dll', 'Microsoft.Build.Conversion.v4.0.dll', 'Microsoft.Build.Engine.dll',
    'Microsoft.Activities.Build.dll', 'XamlBuildTask.dll', 'XsdBuildTask.dll', 'MSBuild.exe', 'MSBuild.exe.config', 'MSBuild.rsp',
    'dfsvc.exe', 'SOS.dll', 'mscordacwks.dll', 'mscordbi.dll',
    'aspnet_perf.ini', 'aspnet_perf2.ini', 'Microsoft.Windows.ApplicationServer.Applications.45.man'
)
$dropFwFileSet = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)
foreach ($f in $dropFwFiles) { [void]$dropFwFileSet.Add($f) }

$fwSrc = "$srcRoot\$keepFw\v4.0.30319"
$fwDst = "$OutputDir\$keepFw\v4.0.30319"
Get-ChildItem -LiteralPath $fwSrc | ForEach-Object {
    if ($_.PSIsContainer) {
        if ($dropFwDirs -contains $_.Name) { return }
        Copy-Item -LiteralPath $_.FullName -Destination (Join-Path $fwDst $_.Name) -Recurse -Force
    } else {
        if ($dropFwFileSet.Contains($_.Name)) { return }
        Copy-Item -LiteralPath $_.FullName -Destination (Join-Path $fwDst $_.Name) -Force
    }
}

# Copy filtered GAC_64/GAC_32 and GAC_MSIL
foreach ($gacName in @($keepGac, 'GAC_MSIL')) {
    $gSrc = "$srcRoot\assembly\$gacName"
    $gDst = "$OutputDir\assembly\$gacName"
    Get-ChildItem -LiteralPath $gSrc -Directory | ForEach-Object {
        if (Should-DropName $_.Name) { return }
        Copy-Item -LiteralPath $_.FullName -Destination (Join-Path $gDst $_.Name) -Recurse -Force
    }
}

# Deduplicate byte-identical DLLs between Framework(64)\v4.0.30319\ and assembly\GAC_*\ using relative NTFS symlinks
# (preserved at 0 bytes by Windows Docker COPY --from; keep mscorlib.dll as a real file for CLR bootstrap).
$gacMap = @{}
$outRootNorm = (Resolve-Path -LiteralPath $OutputDir).Path.TrimEnd('\')
Get-ChildItem -LiteralPath "$OutputDir\assembly" -Recurse -File -Filter '*.dll' | ForEach-Object {
    $gacMap[$_.Name.ToLowerInvariant()] = $_.FullName
}
$linkedCount = 0
$linkedBytes = 0L
Get-ChildItem -LiteralPath $fwDst -File -Filter '*.dll' | ForEach-Object {
    $key = $_.Name.ToLowerInvariant()
    if ($key -eq 'mscorlib.dll') { return }
    if ($gacMap.ContainsKey($key)) {
        $gacFile = Get-Item -LiteralPath $gacMap[$key]
        if ($gacFile.Length -eq $_.Length) {
            $h1 = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash
            $h2 = (Get-FileHash -LiteralPath $gacFile.FullName -Algorithm SHA256).Hash
            if ($h1 -eq $h2) {
                $relUnderRoot = $gacFile.FullName.Substring($outRootNorm.Length + 1)
                $relTarget = "..\..\$relUnderRoot"
                Remove-Item -LiteralPath $_.FullName -Force
                $null = cmd /c "mklink `"$($_.FullName)`" `"$relTarget`"" 2>&1
                if ($LASTEXITCODE -eq 0) {
                    $linkedCount++
                    $linkedBytes += $gacFile.Length
                } else {
                    Copy-Item -LiteralPath $gacFile.FullName -Destination $_.FullName -Force
                }
            }
        }
    }
}
$realFiles = Get-ChildItem -LiteralPath $OutputDir -Recurse -File | Where-Object { -not $_.Attributes.HasFlag([System.IO.FileAttributes]::ReparsePoint) }
$realBytes = ($realFiles | Measure-Object -Property Length -Sum).Sum
Write-Host ("[OK] Trimmed .NET Framework ($Arch): {0} real files ({1:N2} MB), {2} relative symlinks saving {3:N2} MB" -f `
    $realFiles.Count, ($realBytes / 1MB), $linkedCount, ($linkedBytes / 1MB))
