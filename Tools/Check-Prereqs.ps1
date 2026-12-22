#Requires -Version 5.1
<#
.SYNOPSIS
    Geliştirme ortamını denetler: Unreal Engine, Visual Studio, Git, Git LFS, GitHub CLI, proje yolu, disk.

.DESCRIPTION
    Hiçbir şeyi değiştirmez ve kurmaz; yalnızca okur ve neyin eksik olduğunu söyler.
    Her HATA satırının altında ne yapılacağı yazar.

.EXAMPLE
    .\Tools\Check-Prereqs.ps1
#>
[CmdletBinding()]
param(
    # Proje + motor önbelleği için önerilen en az boş alan (GB)
    [int]$MinFreeGB = 60,
    # Proje yolu bu uzunluğu geçerse uyarı verilir (Windows'un 260 karakter sınırına pay bırakmak için)
    [int]$MaxRootPathLength = 50
)

Set-StrictMode -Version Latest
# Harici araçların hata çıktısı betiği durdurmasın; her denetim kendi sonucunu raporlar.
$ErrorActionPreference = 'Continue'

$RepoRoot = Split-Path -Parent $PSScriptRoot
$script:Failures = 0
$script:Warnings = 0

function Write-Result {
    param(
        [ValidateSet('OK', 'UYARI', 'HATA')][string]$Level,
        [string]$Message,
        [string]$Hint = ''
    )

    if ($Level -eq 'OK') {
        Write-Host "[ OK  ] $Message" -ForegroundColor Green
    }
    elseif ($Level -eq 'UYARI') {
        Write-Host "[UYARI] $Message" -ForegroundColor Yellow
        $script:Warnings++
    }
    else {
        Write-Host "[HATA ] $Message" -ForegroundColor Red
        $script:Failures++
    }

    if ($Hint) {
        Write-Host "        -> $Hint" -ForegroundColor DarkGray
    }
}

function Test-Tool {
    param([string]$Name)
    return [bool](Get-Command $Name -ErrorAction SilentlyContinue)
}

Write-Host ''
Write-Host 'EGE Bodycam - ortam denetimi' -ForegroundColor Cyan
Write-Host "Proje kökü: $RepoRoot"
Write-Host ''

# --- 1. Proje dosyası ----------------------------------------------------------
$WantedEngine = ''
$UProjectPath = Join-Path $RepoRoot 'EGEBodycam.uproject'
if (Test-Path -LiteralPath $UProjectPath) {
    try {
        $Project = Get-Content -LiteralPath $UProjectPath -Raw | ConvertFrom-Json
        $WantedEngine = [string]$Project.EngineAssociation
        Write-Result 'OK' "EGEBodycam.uproject bulundu (hedef motor: $WantedEngine)."
    }
    catch {
        Write-Result 'HATA' 'EGEBodycam.uproject okunamadı (geçersiz JSON).' 'Dosyayı repodaki haliyle geri yükle: git checkout -- EGEBodycam.uproject'
    }
}
else {
    Write-Result 'HATA' 'EGEBodycam.uproject bulunamadı.' 'Bu betik proje kökündeki Tools klasöründen çalışmalı.'
}

# --- 2. Proje yolu --------------------------------------------------------------
if ($RepoRoot -match '[^\u0000-\u007F]') {
    Write-Result 'HATA' 'Proje yolunda ASCII olmayan karakter var (ç, ş, ğ, ı, ö, ü ...).' 'Projeyi D:\Dev\EGE gibi bir yola taşı; Unreal derleme araçları bu yollarda hata verebilir.'
}
elseif ($RepoRoot -match '\s') {
    Write-Result 'UYARI' 'Proje yolunda boşluk var.' 'Çalışır, ama D:\Dev\EGE gibi boşluksuz bir yol sorun çıkarma ihtimalini azaltır.'
}
else {
    Write-Result 'OK' 'Proje yolunda boşluk veya özel karakter yok.'
}

if ($RepoRoot.Length -gt $MaxRootPathLength) {
    Write-Result 'UYARI' "Proje yolu uzun ($($RepoRoot.Length) karakter)." 'Windows 260 karakter sınırı derlemede sorun çıkarabilir; D:\Dev\EGE gibi kısa bir yol kullan.'
}

# --- 3. Disk alanı --------------------------------------------------------------
try {
    $DriveName = $RepoRoot.Substring(0, 1)
    $Drive = Get-PSDrive -Name $DriveName -ErrorAction Stop
    $FreeGB = [math]::Round($Drive.Free / 1GB, 1)
    if ($FreeGB -lt $MinFreeGB) {
        Write-Result 'UYARI' "${DriveName}: sürücüsünde $FreeGB GB boş alan var (önerilen en az $MinFreeGB GB)." 'Shader önbelleği, Megascans paketleri ve paketleme çıktısı hızla büyür.'
    }
    else {
        Write-Result 'OK' "${DriveName}: sürücüsünde $FreeGB GB boş alan var."
    }
}
catch {
    Write-Result 'UYARI' 'Disk alanı okunamadı.'
}

# --- 4. Unreal Engine -----------------------------------------------------------
$Engines = @()
$LauncherDat = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'
if (Test-Path -LiteralPath $LauncherDat) {
    try {
        $LauncherData = Get-Content -LiteralPath $LauncherDat -Raw | ConvertFrom-Json
        foreach ($Item in @($LauncherData.InstallationList)) {
            $AppName = [string]$Item.AppName
            if ($AppName -like 'UE_*') {
                $Engines += [pscustomobject]@{
                    Version = $AppName.Substring(3)
                    Path    = [string]$Item.InstallLocation
                }
            }
        }
    }
    catch {
        Write-Result 'UYARI' 'Epic Games Launcher kurulum listesi okunamadı.'
    }
}

if ($Engines.Count -eq 0) {
    Write-Result 'HATA' 'Kurulu Unreal Engine bulunamadı.' "Epic Games Launcher > Unreal Engine > Library > '+' ile $WantedEngine sürümünü kur."
}
else {
    $Installed = ($Engines | ForEach-Object { $_.Version }) -join ', '
    $Match = @($Engines | Where-Object { $_.Version -eq $WantedEngine })
    if ($Match.Count -gt 0) {
        $EnginePath = $Match[0].Path
        $EditorExe = Join-Path $EnginePath 'Engine\Binaries\Win64\UnrealEditor.exe'
        $RunUat = Join-Path $EnginePath 'Engine\Build\BatchFiles\RunUAT.bat'
        if ((Test-Path -LiteralPath $EditorExe) -and (Test-Path -LiteralPath $RunUat)) {
            Write-Result 'OK' "Unreal Engine $WantedEngine kurulu: $EnginePath"
        }
        else {
            Write-Result 'HATA' "Unreal Engine $WantedEngine kaydı var ama dosyaları eksik: $EnginePath" "Launcher'da motorun yanındaki oktan 'Verify' çalıştır."
        }
    }
    else {
        Write-Result 'UYARI' "Proje $WantedEngine istiyor; kurulu sürümler: $Installed." ".uproject dosyasına sağ tıkla > 'Switch Unreal Engine version' ile kurulu sürümü seç ya da Launcher'dan $WantedEngine kur."
    }
}

# --- 5. Visual Studio + C++ araç zinciri -------------------------------------------
$VsWhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (Test-Path -LiteralPath $VsWhere) {
    $VsPaths = @(& $VsWhere -all -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)
    $VsPaths = @($VsPaths | Where-Object { $_ })

    if ($VsPaths.Count -eq 0) {
        Write-Result 'HATA' 'Visual Studio kurulu ama C++ derleyicisi (MSVC) yok.' "Visual Studio Installer > Modify > 'Game development with C++' iş yükünü işaretle."
    }
    else {
        foreach ($VsPath in $VsPaths) {
            $Toolsets = ''
            $MsvcDir = Join-Path $VsPath 'VC\Tools\MSVC'
            if (Test-Path -LiteralPath $MsvcDir) {
                $Toolsets = (Get-ChildItem -LiteralPath $MsvcDir -Directory | ForEach-Object { $_.Name }) -join ', '
            }
            Write-Result 'OK' "Visual Studio C++ araçları: $VsPath"
            if ($Toolsets) {
                Write-Host "        MSVC araç zincirleri: $Toolsets" -ForegroundColor DarkGray
            }
        }
        Write-Host '        UE 5.9: en düşük MSVC 14.38, önerilen 14.50 (VS 2026); motor 14.44 ile derlendi. Derleme farklı bir sürüm isterse' -ForegroundColor DarkGray
        Write-Host '        hata mesajındaki sürümü Visual Studio Installer > Individual components altından kur.' -ForegroundColor DarkGray
    }
}
else {
    Write-Result 'HATA' 'Visual Studio bulunamadı.' "Visual Studio Community kur ve 'Game development with C++' iş yükünü işaretle (Docs\Faz1-Kurulum.md, bölüm 1)."
}

# --- 6. Git, Git LFS, GitHub CLI -----------------------------------------------------
if (Test-Tool 'git') {
    $GitVersion = (& git --version) -join ' '
    Write-Result 'OK' $GitVersion

    & git lfs version *> $null
    if ($LASTEXITCODE -eq 0) {
        Write-Result 'OK' 'Git LFS kurulu.'
    }
    else {
        Write-Result 'HATA' 'Git LFS bulunamadı.' 'winget install --id GitHub.GitLFS -e'
    }
}
else {
    Write-Result 'HATA' 'Git bulunamadı.' 'winget install --id Git.Git -e   (kurulumdan sonra terminali kapatıp aç)'
}

if (Test-Tool 'gh') {
    & gh auth status *> $null
    if ($LASTEXITCODE -eq 0) {
        Write-Result 'OK' 'GitHub CLI kurulu ve oturum açık.'
    }
    else {
        Write-Result 'HATA' 'GitHub CLI kurulu ama oturum açık değil.' 'gh auth login'
    }
}
else {
    Write-Result 'HATA' 'GitHub CLI (gh) bulunamadı.' 'winget install --id GitHub.cli -e   (kurulumdan sonra terminali kapatıp aç)'
}

# --- Özet -------------------------------------------------------------------------
Write-Host ''
if ($script:Failures -eq 0) {
    Write-Host "Hazır. ($($script:Warnings) uyarı)" -ForegroundColor Green
    exit 0
}

Write-Host "$($script:Failures) hata, $($script:Warnings) uyarı. Hataları giderip betiği yeniden çalıştır." -ForegroundColor Red
exit 1
