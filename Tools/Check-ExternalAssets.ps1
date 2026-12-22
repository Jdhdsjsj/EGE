#Requires -Version 5.1
<#
.SYNOPSIS
    Repoya girmeyen harici içerik paketlerini (Fab, Megascans, Launcher paketleri) manifest ile karşılaştırır.

.DESCRIPTION
    Content/ altında Content/EGE/ dışındaki her klasör haricidir ve .gitignore tarafından dışlanır.
    Bu betik iki yönlü denetim yapar:
      1. Manifestte yazan her paketin klasörü diskte var mı?  (yoksa: harita/Blueprint referansları kırılır)
      2. Diskteki her harici klasör manifestte kayıtlı mı?    (değilse: başka bir bilgisayarda yeniden kurulamaz)

    Hiçbir dosyayı değiştirmez.

.PARAMETER ShowSize
    Her harici klasörün disk boyutunu da hesaplar (büyük kütüphanelerde yavaştır).

.EXAMPLE
    .\Tools\Check-ExternalAssets.ps1 -ShowSize
#>
[CmdletBinding()]
param(
    [switch]$ShowSize
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$RepoRoot = Split-Path -Parent $PSScriptRoot
$ContentDir = Join-Path $RepoRoot 'Content'
$ManifestPath = Join-Path $PSScriptRoot 'ExternalAssets.manifest.json'

# Content/ altında bize ait olan veya motorun kendi ürettiği klasörler (harici sayılmaz)
$OwnedFolders = @('EGE', '__ExternalActors__', '__ExternalObjects__', 'Developers', 'Collections')

if (-not (Test-Path -LiteralPath $ManifestPath)) {
    throw "Manifest bulunamadı: $ManifestPath"
}

$Manifest = Get-Content -LiteralPath $ManifestPath -Raw -Encoding UTF8 | ConvertFrom-Json
$Packs = @($Manifest.packs)
$Problems = 0

Write-Host ''
Write-Host "Harici içerik denetimi ($($Packs.Count) kayıtlı paket)" -ForegroundColor Cyan
Write-Host ''

# --- 1. Manifestteki paketler diskte mi? ---------------------------------------------
$RecordedPaths = @()
foreach ($Pack in $Packs) {
    $RelativePath = ([string]$Pack.path).Trim('/').Replace('\', '/')
    $RecordedPaths += $RelativePath
    $FullPath = Join-Path $RepoRoot ($RelativePath.Replace('/', '\'))

    if (Test-Path -LiteralPath $FullPath -PathType Container) {
        Write-Host "[ OK  ] $($Pack.name)  ->  $RelativePath" -ForegroundColor Green
    }
    else {
        $Problems++
        Write-Host "[EKSIK] $($Pack.name)  ->  $RelativePath" -ForegroundColor Red
        Write-Host "        Kaynak: $($Pack.source)" -ForegroundColor DarkGray
    }
}

# --- 2. Diskteki harici klasörler manifestte mi? ------------------------------------------
if (Test-Path -LiteralPath $ContentDir -PathType Container) {
    $ExternalDirs = @(Get-ChildItem -LiteralPath $ContentDir -Directory | Where-Object { $OwnedFolders -notcontains $_.Name })

    foreach ($Dir in $ExternalDirs) {
        $Relative = "Content/$($Dir.Name)"
        $Covered = @($RecordedPaths | Where-Object { ($_ -eq $Relative) -or ($_.StartsWith("$Relative/")) })

        $SizeText = ''
        if ($ShowSize) {
            $Sum = (Get-ChildItem -LiteralPath $Dir.FullName -Recurse -File -ErrorAction SilentlyContinue | Measure-Object -Property Length -Sum).Sum
            if ($null -eq $Sum) { $Sum = 0 }
            $SizeText = "  ({0:N1} GB)" -f ($Sum / 1GB)
        }

        if ($Covered.Count -eq 0) {
            $Problems++
            Write-Host "[KAYITSIZ] $Relative$SizeText" -ForegroundColor Yellow
            Write-Host "        Bu klasör repoya girmiyor ve manifestte de yok. Tools\ExternalAssets.manifest.json dosyasına ekle." -ForegroundColor DarkGray
        }
        elseif ($ShowSize) {
            Write-Host "[ OK  ] $Relative$SizeText" -ForegroundColor Green
        }
    }
}

Write-Host ''
if ($Problems -eq 0) {
    Write-Host 'Harici içerik manifestle uyumlu.' -ForegroundColor Green
    exit 0
}

Write-Host "$Problems uyumsuzluk var." -ForegroundColor Red
exit 1
