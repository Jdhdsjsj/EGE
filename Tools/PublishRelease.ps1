#Requires -Version 5.1
<#
.SYNOPSIS
    Verilen sürümü paketler (gerekirse) ve GitHub Releases'a yükler.

.DESCRIPTION
    Sırasıyla:
      1. Sürüm numarasını, araçları ve gh oturumunu denetler.
      2. Çalışma ağacının temiz olduğunu doğrular.
      3. Config\DefaultGame.ini içindeki ProjectVersion farklıysa günceller, commit atar.
      4. Geçerli dalı uzak depoya gönderir (etiket uzaktaki bir commit'e bağlanmak zorunda).
      5. Bu commit'ten üretilmiş paket yoksa (ya da -Build verildiyse) Tools\BuildAndPackage.ps1 çalıştırır.
      6. Her dosyanın GitHub'ın 2 GiB sınırının altında olduğunu denetler.
      7. Sürüm yoksa 'gh release create' ile oluşturur, varsa dosyaları yeniler.
      8. İndirme bağlantısını yazar.

    Zorla push yapmaz; var olan bir etiketi başka bir commit'e taşımaz.

.PARAMETER Version
    v0.1.0 ya da 0.1.0 biçiminde sürüm numarası.

.PARAMETER Build
    Hazır paket olsa bile yeniden paketler.

.EXAMPLE
    .\Tools\PublishRelease.ps1 -Version v0.1.0

.EXAMPLE
    .\Tools\PublishRelease.ps1 -Version v0.2.0 -Prerelease -Notes "Faz 2: bodycam kamera sistemi"
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$Version,
    [switch]$Build,
    [switch]$Prerelease,
    [switch]$Draft,
    [string]$Notes = '',
    [string]$RemoteName = ''
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

. "$PSScriptRoot\Common.ps1"

Set-Location -LiteralPath $script:EgeRepoRoot

$CleanVersion = ConvertTo-EgeVersion $Version
$Tag = "v$CleanVersion"
$DistDir = Join-Path $script:EgeRepoRoot 'Dist'
$BaseName = "$($script:EgeProductName)-$Tag"
$SetupExe = Join-Path $DistDir "$BaseName-Setup.exe"
$InfoFile = Join-Path $DistDir 'build-info.json'

Write-Host ''
Write-Host "EGE Bodycam - yayın ($Tag)" -ForegroundColor Cyan

# -----------------------------------------------------------------------------
Write-Step '1. Araçlar ve oturum'

if (-not (Get-Command git -ErrorAction SilentlyContinue)) { throw 'Git bulunamadı.' }
$GhExe = Find-EgeGh
if (-not $GhExe) { throw 'GitHub CLI (gh) bulunamadı. Önce .\Tools\Bootstrap.ps1 çalıştır.' }

$Auth = Invoke-Native -Exe $GhExe -Arguments @('auth', 'status') -AllowFail -Quiet
if ($Auth.Code -ne 0) { throw "GitHub CLI oturumu açık değil. Önce 'gh auth login' çalıştır." }

# Uzak depo: verilen ad, yoksa EGE, yoksa origin, yoksa ilk bulunan.
$Remotes = @((Invoke-Native -Exe 'git' -Arguments @('remote') -Quiet).Output -split "`n" | ForEach-Object { $_.Trim() } | Where-Object { $_ })
if ($Remotes.Count -eq 0) { throw 'Bu depoda uzak (remote) tanımlı değil. Önce .\Tools\InitRepo.ps1 çalıştır.' }
if (-not $RemoteName) {
    $RemoteName = $Remotes[0]
    foreach ($Candidate in @('EGE', 'origin')) {
        if ($Remotes -contains $Candidate) { $RemoteName = $Candidate; break }
    }
}
elseif ($Remotes -notcontains $RemoteName) {
    throw "Uzak depo bulunamadı: $RemoteName"
}

$RemoteUrl = (Invoke-Native -Exe 'git' -Arguments @('remote', 'get-url', $RemoteName) -Quiet).Output.Trim()
if ($RemoteUrl -notmatch 'github\.com[:/]+([^/]+)/([^/]+?)(\.git)?/?$') {
    throw "Uzak adres bir GitHub deposu değil: $RemoteUrl"
}
$Slug = "$($Matches[1])/$($Matches[2])"
Write-Host "    Depo: $Slug (uzak: $RemoteName)"

# -----------------------------------------------------------------------------
Write-Step '2. Çalışma ağacı'

$Dirty = (Invoke-Native -Exe 'git' -Arguments @('status', '--porcelain') -Quiet).Output.Trim()
if ($Dirty) {
    Write-Host $Dirty
    throw 'Commit edilmemiş değişiklik var. Yayın, depodaki bir commit ile birebir eşleşmeli; önce commit at.'
}
Write-Host '    Temiz.'

# -----------------------------------------------------------------------------
Write-Step '3. Sürüm numarası'

$Current = Get-EgeProjectVersion
if ($Current -eq $CleanVersion) {
    Write-Host "    ProjectVersion zaten $CleanVersion."
}
else {
    $Utf8 = New-Object System.Text.UTF8Encoding($false)
    $IniText = [System.IO.File]::ReadAllText($script:EgeDefaultGameIni)
    $Pattern = '(?m)^ProjectVersion=.*$'
    $NewText = [regex]::Replace($IniText, $Pattern, "ProjectVersion=$CleanVersion")
    [System.IO.File]::WriteAllText($script:EgeDefaultGameIni, $NewText, $Utf8)

    Invoke-Native -Exe 'git' -Arguments @('add', '--', 'Config/DefaultGame.ini') -Quiet | Out-Null
    Invoke-Native -Exe 'git' -Arguments @('commit', '-m', "Surum $CleanVersion") -Quiet | Out-Null
    Write-Host "    ProjectVersion $Current -> $CleanVersion (commit atıldı)."
}

# -----------------------------------------------------------------------------
Write-Step '4. Uzak depoya gönderiliyor'

$Push = Invoke-Native -Exe 'git' -Arguments @('push', $RemoteName, 'HEAD') -AllowFail
if ($Push.Code -ne 0) {
    throw "Push reddedildi. Uzak depoda yeni commit'ler olabilir: 'git pull --rebase $RemoteName' sonrası yeniden dene. (Zorla push yapılmaz.)"
}
$HeadFull = (Invoke-Native -Exe 'git' -Arguments @('rev-parse', 'HEAD') -Quiet).Output.Trim()
$HeadShort = Get-EgeGitCommit

# -----------------------------------------------------------------------------
Write-Step '5. Paket'

$NeedsBuild = [bool]$Build
if (-not $NeedsBuild) {
    if ((-not (Test-Path -LiteralPath $SetupExe -PathType Leaf)) -or (-not (Test-Path -LiteralPath $InfoFile -PathType Leaf))) {
        $NeedsBuild = $true
        Write-Host '    Hazır paket yok; paketlenecek.'
    }
    else {
        $Info = Get-Content -LiteralPath $InfoFile -Raw | ConvertFrom-Json
        if (([string]$Info.commit -ne $HeadShort) -or ([string]$Info.version -ne $CleanVersion)) {
            $NeedsBuild = $true
            Write-Host "    Hazır paket başka bir commit'ten ($($Info.commit)); yeniden paketlenecek."
        }
    }
}

if ($NeedsBuild) {
    & (Join-Path $PSScriptRoot 'BuildAndPackage.ps1')
    if (-not (Test-Path -LiteralPath $SetupExe -PathType Leaf)) {
        throw "Paketleme sonrası kurulum dosyası bulunamadı: $SetupExe"
    }
}
else {
    Write-Host "    Bu commit'ten ($HeadShort) üretilmiş hazır paket kullanılacak."
}

$Assets = @(Get-ChildItem -LiteralPath $DistDir -File | Where-Object { $_.Name.StartsWith("$BaseName-") })
if ($Assets.Count -eq 0) { throw "Yüklenecek dosya yok: $DistDir\$BaseName-*" }

# -----------------------------------------------------------------------------
Write-Step '6. Boyut denetimi'

$TooLarge = @($Assets | Where-Object { $_.Length -ge $script:EgeMaxReleaseAssetBytes })
foreach ($Asset in $Assets) {
    Write-Host ("    {0,-44} {1,10}" -f $Asset.Name, (Format-EgeSize $Asset.Length))
}
if ($TooLarge.Count -gt 0) {
    $Names = ($TooLarge | ForEach-Object { $_.Name }) -join ', '
    throw "GitHub Releases dosya başına 2 GiB'tan büyük dosya kabul etmez: $Names. Bu dosyaları Dist klasöründen çıkarıp yeniden dene (kurulum zaten parçalı üretilir)."
}

# -----------------------------------------------------------------------------
Write-Step '7. GitHub Release'

$AssetPaths = @($Assets | ForEach-Object { $_.FullName })
$Existing = Invoke-Native -Exe $GhExe -Arguments @('release', 'view', $Tag, '--repo', $Slug) -AllowFail -Quiet

if ($Existing.Code -eq 0) {
    Write-Host "    $Tag zaten var; dosyalar yenileniyor."
    Invoke-Native -Exe $GhExe -Arguments (@('release', 'upload', $Tag) + $AssetPaths + @('--repo', $Slug, '--clobber')) | Out-Null
}
else {
    $Body = New-Object System.Collections.Generic.List[string]
    if ($Notes) {
        $Body.Add($Notes)
        $Body.Add('')
    }
    $Body.Add('## Kurulum')
    $Body.Add('')
    $Body.Add("- **Kurulum:** ``$BaseName-Setup.exe`` dosyasını indir ve çalıştır. Yanında ``.bin`` uzantılı dosyalar varsa hepsini aynı klasöre indir.")
    $Body.Add("- **Kurulumsuz:** ``$BaseName-Portable.zip`` dosyasını bir klasöre aç, ``EGEBodycam.exe`` dosyasını çalıştır.")
    $Body.Add('')
    $Body.Add('Dosyalar dijital olarak imzalı değildir; Windows SmartScreen uyarı verirse "Ek bilgi" > "Yine de çalıştır".')
    $Body.Add('')
    $Body.Add('Gereksinim: Windows 10/11 64-bit, DirectX 12 ve Shader Model 6 destekli ekran kartı.')

    $NotesFile = Join-Path $script:EgeLogDir 'release-notes.md'
    if (-not (Test-Path -LiteralPath $script:EgeLogDir)) {
        New-Item -ItemType Directory -Path $script:EgeLogDir -Force | Out-Null
    }
    [System.IO.File]::WriteAllLines($NotesFile, $Body, (New-Object System.Text.UTF8Encoding($false)))

    $CreateArguments = @('release', 'create', $Tag) + $AssetPaths + @(
        '--repo', $Slug,
        '--target', $HeadFull,
        '--title', "EGE Bodycam $Tag",
        '--notes-file', $NotesFile,
        '--generate-notes'
    )
    if ($Prerelease) { $CreateArguments += '--prerelease' }
    if ($Draft) { $CreateArguments += '--draft' }

    Invoke-Native -Exe $GhExe -Arguments $CreateArguments | Out-Null
}

# -----------------------------------------------------------------------------
$ReleaseUrl = "https://github.com/$Slug/releases/tag/$Tag"
$DownloadUrl = "https://github.com/$Slug/releases/download/$Tag/$BaseName-Setup.exe"

Write-Host ''
Write-Host "Yayınlandı: $ReleaseUrl" -ForegroundColor Green
Write-Host "İndirme:    $DownloadUrl" -ForegroundColor Green
