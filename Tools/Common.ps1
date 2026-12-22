#Requires -Version 5.1
<#
.SYNOPSIS
    Bootstrap, BuildAndPackage ve PublishRelease betiklerinin ortak yardımcıları.

.DESCRIPTION
    Tek başına çalıştırılmaz; diğer betikler dot-source ile yükler:
        . "$PSScriptRoot\Common.ps1"
#>

Set-StrictMode -Version Latest

$script:EgeRepoRoot = Split-Path -Parent $PSScriptRoot
$script:EgeProjectName = 'EGEBodycam'
$script:EgeProductName = 'EGE-Bodycam'
$script:EgeUProject = Join-Path $script:EgeRepoRoot 'EGEBodycam.uproject'
$script:EgeDefaultGameIni = Join-Path $script:EgeRepoRoot 'Config\DefaultGame.ini'
$script:EgeLogDir = Join-Path $script:EgeRepoRoot 'Saved\EGE'

# GitHub Releases dosya başına 2 GiB'tan büyük dosya kabul etmez; pay bırakılır.
$script:EgeMaxReleaseAssetBytes = [int64]2000000000

function Write-Step {
    param([string]$Text)
    Write-Host ''
    Write-Host "==> $Text" -ForegroundColor Cyan
}

# Harici bir programı çalıştırır, çıktısını toplar ve çıkış kodunu denetler.
# Windows PowerShell 5.1'de stderr yönlendirmesi 'Stop' modunda sahte hata ürettiği için
# çağrı süresince hata tercihi 'Continue' yapılır.
function Invoke-Native {
    param(
        [Parameter(Mandatory = $true)][string]$Exe,
        [string[]]$Arguments = @(),
        [switch]$AllowFail,
        [switch]$Quiet
    )

    $Lines = @()
    $Code = 0
    $Previous = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try {
        $Lines = @(& $Exe @Arguments 2>&1 | ForEach-Object { "$_" })
        $Code = $LASTEXITCODE
    }
    finally {
        $ErrorActionPreference = $Previous
    }

    if (-not $Quiet) {
        foreach ($Line in $Lines) { Write-Host "    $Line" }
    }

    if (($Code -ne 0) -and (-not $AllowFail)) {
        if ($Quiet) {
            foreach ($Line in $Lines) { Write-Host "    $Line" }
        }
        throw "Komut başarısız oldu (çıkış kodu $Code): $Exe $($Arguments -join ' ')"
    }

    return [pscustomobject]@{
        Code   = $Code
        Output = ($Lines -join "`n")
    }
}

# Uzun süren bir programı (derleme, cook) çalıştırır; çıktıyı hem ekrana hem UTF-8 bir log dosyasına akıtır.
# Çıkış kodunu döndürür; sıfır dışı kodda hata fırlatmaz, kararı çağıran verir.
function Invoke-NativeLogged {
    param(
        [Parameter(Mandatory = $true)][string]$Exe,
        [string[]]$Arguments = @(),
        [Parameter(Mandatory = $true)][string]$LogFile
    )

    $LogFolder = Split-Path -Parent $LogFile
    if (-not (Test-Path -LiteralPath $LogFolder)) {
        New-Item -ItemType Directory -Path $LogFolder -Force | Out-Null
    }

    $Encoding = New-Object System.Text.UTF8Encoding($false)
    $Writer = New-Object System.IO.StreamWriter($LogFile, $false, $Encoding)
    $Code = 0
    $Previous = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try {
        & $Exe @Arguments 2>&1 | ForEach-Object {
            $Line = "$_"
            $Writer.WriteLine($Line)
            Write-Host $Line
        }
        $Code = $LASTEXITCODE
    }
    finally {
        $ErrorActionPreference = $Previous
        $Writer.Dispose()
    }

    return $Code
}

# Kurulumdan sonra bu oturumun PATH değişkenini kayıt defterindeki güncel değerle yeniler.
function Update-EgeSessionPath {
    $Machine = [Environment]::GetEnvironmentVariable('Path', 'Machine')
    $User = [Environment]::GetEnvironmentVariable('Path', 'User')
    $env:Path = (@($Machine, $User) | Where-Object { $_ }) -join ';'
}

# Bir aracı önce PATH'te, sonra bilinen kurulum yollarında arar; bulursa tam yolunu döndürür.
function Find-EgeTool {
    param(
        [Parameter(Mandatory = $true)][string]$Name,
        [string[]]$KnownPaths = @()
    )

    $Command = Get-Command $Name -ErrorAction SilentlyContinue
    if ($Command) { return $Command.Source }

    foreach ($Candidate in $KnownPaths) {
        if ($Candidate -and (Test-Path -LiteralPath $Candidate -PathType Leaf)) { return $Candidate }
    }

    return $null
}

function Get-EgeEngineAssociation {
    $Project = Get-Content -LiteralPath $script:EgeUProject -Raw | ConvertFrom-Json
    return [string]$Project.EngineAssociation
}

# İstenen sürümdeki Unreal Engine kurulumunun kök klasörünü bulur; yoksa $null döndürür.
function Find-EgeEngineRoot {
    param([Parameter(Mandatory = $true)][string]$Version)

    $Candidates = @()

    # 0) Elle verilen yol (EGE_ENGINE_ROOT ortam değişkeni)
    if ($env:EGE_ENGINE_ROOT) { $Candidates += [string]$env:EGE_ENGINE_ROOT }

    # 1) Epic Games Launcher kaydı
    $LauncherDat = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'
    if (Test-Path -LiteralPath $LauncherDat) {
        try {
            $Data = Get-Content -LiteralPath $LauncherDat -Raw | ConvertFrom-Json
            foreach ($Item in @($Data.InstallationList)) {
                if ([string]$Item.AppName -eq "UE_$Version") { $Candidates += [string]$Item.InstallLocation }
            }
        }
        catch {
            Write-Host "    Launcher kurulum listesi okunamadı; diğer yollar deneniyor." -ForegroundColor DarkGray
        }
    }

    # 2) Kayıt defteri
    try {
        $Key = Get-ItemProperty -LiteralPath "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$Version" -ErrorAction Stop
        $Candidates += [string]$Key.InstalledDirectory
    }
    catch {
        # Bu anahtar her kurulumda bulunmaz; sorun değil.
    }

    # 3) Bilinen kurulum yolları: Program Files, kullanıcı klasörü ve her sabit sürücünün kökü.
    #    Launcher, kütüphane klasörü elle seçildiğinde motoru buralardan birine kurar.
    $Candidates += (Join-Path $env:ProgramFiles "Epic Games\UE_$Version")
    $Candidates += (Join-Path $env:USERPROFILE "Epic Games\UE_$Version")
    foreach ($Drive in @([System.IO.DriveInfo]::GetDrives() | Where-Object { $_.DriveType -eq 'Fixed' -and $_.IsReady })) {
        $Candidates += (Join-Path $Drive.RootDirectory.FullName "Epic Games\UE_$Version")
        $Candidates += (Join-Path $Drive.RootDirectory.FullName "Program Files\Epic Games\UE_$Version")
        $Candidates += (Join-Path $Drive.RootDirectory.FullName "UE_$Version")
    }

    foreach ($Candidate in $Candidates) {
        if (-not $Candidate) { continue }
        $BuildBat = Join-Path $Candidate 'Engine\Build\BatchFiles\Build.bat'
        if (-not (Test-Path -LiteralPath $BuildBat -PathType Leaf)) { continue }

        # Klasör adı yanıltmasın: sürümü motorun kendi Build.version dosyasından doğrula.
        $VersionFile = Join-Path $Candidate 'Engine\Build\Build.version'
        if (Test-Path -LiteralPath $VersionFile -PathType Leaf) {
            try {
                $Build = Get-Content -LiteralPath $VersionFile -Raw | ConvertFrom-Json
                if ("$($Build.MajorVersion).$($Build.MinorVersion)" -ne $Version) { continue }
            }
            catch {
                # Okunamıyorsa klasör adına güven.
            }
        }
        return $Candidate
    }

    return $null
}

# Kurulu .NET Framework SDK (NETFXSDK) sürümünü döndürür; yoksa $null.
# Editör hedefi SwarmInterface modülünü derler ve UnrealBuildTool bunun için bu kaydı arar
# (MicrosoftPlatformSDK.TryGetNetFxSdkInstallDir). Kayıt yoksa derleme 'Could not find NetFxSDK install dir' ile durur.
function Get-EgeNetFxSdkVersion {
    $Roots = @(
        'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Microsoft SDKs\NETFXSDK',
        'HKLM:\SOFTWARE\Microsoft\Microsoft SDKs\NETFXSDK',
        'HKCU:\SOFTWARE\WOW6432Node\Microsoft\Microsoft SDKs\NETFXSDK',
        'HKCU:\SOFTWARE\Microsoft\Microsoft SDKs\NETFXSDK'
    )
    foreach ($Root in $Roots) {
        if (-not (Test-Path -LiteralPath $Root)) { continue }
        foreach ($Key in @(Get-ChildItem -LiteralPath $Root -ErrorAction SilentlyContinue)) {
            $Props = Get-ItemProperty -LiteralPath $Key.PSPath -ErrorAction SilentlyContinue
            if (-not $Props) { continue }
            if ($Props.PSObject.Properties.Name -notcontains 'KitsInstallationFolder') { continue }
            $Folder = [string]$Props.KitsInstallationFolder
            if ($Folder -and (Test-Path -LiteralPath $Folder)) { return [string]$Key.PSChildName }
        }
    }
    return $null
}

# Yer tutucunun kökü: Saved\EGE\AutoSdk
function Get-EgeNetFxSdkPlaceholderRoot {
    return (Join-Path $script:EgeLogDir 'AutoSdk')
}

# .NET Framework SDK kayıtlı değilken editör hedefinin kurulabilmesini sağlar.
# UnrealBuildTool, SwarmInterface modülünün kuralları için NETFXSDK klasörünün yolunu ister. Launcher ile kurulan
# motorda bu modül derlenmiş gelir; yani SDK'nın içeriği değil, yalnızca yolu gerekir. UnrealBuildTool kayıt
# defterinden önce UE_SDKS_ROOT altındaki AutoSDK düzenine bakar; bu işlev o değişkeni YALNIZCA BU SÜREÇ için
# Saved\EGE\AutoSdk altındaki boş bir yer tutucuya yöneltir. Kayıt defterine ve sisteme dokunmaz.
# UE_SDKS_ROOT zaten başka bir yere ayarlıysa dokunmaz ve $false döndürür.
function Enable-EgeNetFxSdkPlaceholder {
    $Root = Get-EgeNetFxSdkPlaceholderRoot
    if ($env:UE_SDKS_ROOT -and ($env:UE_SDKS_ROOT -ne $Root)) { return $false }

    $Kit = Join-Path $Root 'HostWin64\Win64\Windows Kits\NETFXSDK\4.6.2'
    foreach ($Sub in @('Include\um', 'Lib\um\x64')) {
        New-Item -ItemType Directory -Force -Path (Join-Path $Kit $Sub) | Out-Null
    }
    $Header = Join-Path $Kit 'Include\um\mscoree.h'
    if (-not (Test-Path -LiteralPath $Header -PathType Leaf)) {
        Set-Content -LiteralPath $Header -Encoding ASCII -Value '// EGE placeholder: the real header ships with the .NET Framework Developer Pack.'
    }
    $env:UE_SDKS_ROOT = $Root
    return $true
}

function Get-EgeProjectVersion {
    $Match = Select-String -LiteralPath $script:EgeDefaultGameIni -Pattern '^ProjectVersion=(.+)$' | Select-Object -First 1
    if (-not $Match) { throw "Config\DefaultGame.ini içinde ProjectVersion satırı bulunamadı." }
    return $Match.Matches[0].Groups[1].Value.Trim()
}

# 'v0.1.0' ya da '0.1.0' biçimini doğrular ve başındaki 'v' olmadan döndürür.
function ConvertTo-EgeVersion {
    param([Parameter(Mandatory = $true)][string]$Text)

    $Clean = $Text.Trim()
    if ($Clean.StartsWith('v') -or $Clean.StartsWith('V')) { $Clean = $Clean.Substring(1) }
    if ($Clean -notmatch '^\d+\.\d+\.\d+$') {
        throw "Geçersiz sürüm '$Text'. Beklenen biçim: v0.1.0"
    }
    return $Clean
}

function Find-EgeInnoSetup {
    $Known = @(
        (Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'),
        (Join-Path $env:ProgramFiles 'Inno Setup 6\ISCC.exe'),
        (Join-Path $env:LOCALAPPDATA 'Programs\Inno Setup 6\ISCC.exe')
    )
    return Find-EgeTool -Name 'ISCC' -KnownPaths $Known
}

function Find-EgeGh {
    $Known = @(
        (Join-Path $env:ProgramFiles 'GitHub CLI\gh.exe'),
        (Join-Path $env:LOCALAPPDATA 'Programs\GitHub CLI\gh.exe')
    )
    return Find-EgeTool -Name 'gh' -KnownPaths $Known
}

function Get-EgeGitCommit {
    $Result = Invoke-Native -Exe 'git' -Arguments @('-C', $script:EgeRepoRoot, 'rev-parse', '--short', 'HEAD') -AllowFail -Quiet
    if ($Result.Code -ne 0) { return 'bilinmiyor' }
    return $Result.Output.Trim()
}

function Format-EgeSize {
    param([Parameter(Mandatory = $true)][int64]$Bytes)

    if ($Bytes -ge 1GB) { return ('{0:N2} GB' -f ($Bytes / 1GB)) }
    return ('{0:N1} MB' -f ($Bytes / 1MB))
}

# Herkese açık bir depoya gidecek metinlerde kullanıcı klasörünü gizler.
function Hide-EgeUserPath {
    param([string]$Text)

    if (-not $Text) { return '' }
    return $Text.Replace($env:USERPROFILE, '~')
}
