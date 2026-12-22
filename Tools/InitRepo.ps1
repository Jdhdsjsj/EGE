#Requires -Version 5.1
<#
.SYNOPSIS
    Projeyi Git + Git LFS ile başlatır ve GitHub'daki EGE deposuna ilk push'u yapar.

.DESCRIPTION
    Sırasıyla:
      1. git, git-lfs ve gh araçlarını ve GitHub oturumunu denetler.
      2. Yerel depoyu oluşturur (yoksa), Git LFS'i kurar.
      3. Dosyaları ekler ve repoya girmemesi gereken bir şey (Binaries, Saved, harici içerik,
         LFS'siz büyük dosya) eklenmişse durur.
      4. Commit atar.
      5. GitHub'da <hesap>/EGE deposu yoksa oluşturur, varsa ona bağlanır (uzak ad: EGE).
      6. main dalını push eder. Zorla push (force) ASLA yapmaz.

    Tekrar tekrar çalıştırılabilir; her çalıştırmada yalnızca eksik adımları tamamlar.

.PARAMETER Visibility
    Depo yoksa hangi görünürlükle oluşturulacağı. Releases'tan herkesin .exe indirebilmesi için
    'public' gerekir. Mevcut bir deponun görünürlüğüne dokunulmaz.

.PARAMETER MergeRemote
    Uzak depoda bu bilgisayarda olmayan commit'ler varsa (ör. GitHub'da elle eklenmiş README)
    onları yerel geçmişle birleştirir. Verilmezse betik durur ve ne yapılacağını söyler.

.EXAMPLE
    .\Tools\InitRepo.ps1

.EXAMPLE
    .\Tools\InitRepo.ps1 -CommitMessage "Faz 2: bodycam kamera sistemi"
#>
[CmdletBinding()]
param(
    [string]$RepoName = 'EGE',
    [string]$RemoteName = 'EGE',
    [string]$Branch = 'main',
    [ValidateSet('public', 'private')]
    [string]$Visibility = 'public',
    [string]$CommitMessage = 'Faz 1: proje iskeleti, render/girdi/ses ayarlari, Git + LFS yapisi',
    [int]$MaxPlainFileMB = 50,
    [switch]$MergeRemote
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$RepoRoot = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $RepoRoot

function Write-Step {
    param([string]$Text)
    Write-Host ''
    Write-Host "==> $Text" -ForegroundColor Cyan
}

# Harici bir programı çalıştırır, çıktısını toplar ve çıkış kodunu denetler.
# (Windows PowerShell 5.1'de stderr yönlendirmesi 'Stop' modunda sahte hata ürettiği için
#  çağrı süresince hata tercihi 'Continue' yapılır.)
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

# -----------------------------------------------------------------------------
Write-Step 'Araçlar ve oturum denetleniyor'

foreach ($Tool in @('git', 'gh')) {
    if (-not (Get-Command $Tool -ErrorAction SilentlyContinue)) {
        throw "'$Tool' bulunamadı. Kurulum komutları: Docs\Faz1-Kurulum.md, bölüm 1. (Hızlı denetim: .\Tools\Check-Prereqs.ps1)"
    }
}

$LfsCheck = Invoke-Native -Exe 'git' -Arguments @('lfs', 'version') -AllowFail -Quiet
if ($LfsCheck.Code -ne 0) {
    throw "Git LFS bulunamadı. Kur: winget install --id GitHub.GitLFS -e"
}

$AuthCheck = Invoke-Native -Exe 'gh' -Arguments @('auth', 'status') -AllowFail -Quiet
if ($AuthCheck.Code -ne 0) {
    throw "GitHub CLI oturumu açık değil. Önce 'gh auth login' çalıştır, sonra bu betiği yeniden başlat."
}

if (-not (Test-Path -LiteralPath (Join-Path $RepoRoot 'EGEBodycam.uproject'))) {
    throw "EGEBodycam.uproject bulunamadı. Betik proje kökündeki Tools klasöründen çalışmalı: $RepoRoot"
}

$GitName = (Invoke-Native -Exe 'git' -Arguments @('config', 'user.name') -AllowFail -Quiet).Output.Trim()
$GitMail = (Invoke-Native -Exe 'git' -Arguments @('config', 'user.email') -AllowFail -Quiet).Output.Trim()
if ((-not $GitName) -or (-not $GitMail)) {
    throw "Git kimliği ayarlı değil. Çalıştır:  git config --global user.name ""Adın""   ve   git config --global user.email ""eposta@adresin"""
}
Write-Host "    git, git-lfs, gh hazır. Commit kimliği: $GitName <$GitMail>"

# -----------------------------------------------------------------------------
Write-Step 'Yerel depo hazırlanıyor'

if (-not (Test-Path -LiteralPath (Join-Path $RepoRoot '.git'))) {
    Invoke-Native -Exe 'git' -Arguments @('init', '-b', $Branch) | Out-Null
}
else {
    Write-Host '    Yerel depo zaten var.'
}
Invoke-Native -Exe 'git' -Arguments @('lfs', 'install') | Out-Null

# -----------------------------------------------------------------------------
Write-Step 'Dosyalar ekleniyor ve denetleniyor'

Invoke-Native -Exe 'git' -Arguments @('add', '-A') -Quiet | Out-Null

$StagedText = (Invoke-Native -Exe 'git' -Arguments @('-c', 'core.quotepath=false', 'diff', '--cached', '--name-only') -Quiet).Output
$Staged = @($StagedText -split "`n" | ForEach-Object { $_.Trim() } | Where-Object { $_ })

# 1) Repoya asla girmemesi gereken yollar
$Forbidden = @($Staged | Where-Object {
        ($_ -match '(^|/)(Binaries|Intermediate|Saved|DerivedDataCache|Dist)/') -or
        (($_ -match '^Build/') -and ($_ -notmatch '\.ico$')) -or
        ($_ -match '\.(sln|slnx)$') -or
        (($_ -match '^Content/') -and ($_ -notmatch '^Content/(EGE|__ExternalActors__/EGE|__ExternalObjects__/EGE)/'))
    })

if ($Forbidden.Count -gt 0) {
    Write-Host '    Repoya girmemesi gereken dosyalar eklenmiş:' -ForegroundColor Red
    foreach ($Path in $Forbidden) { Write-Host "      $Path" -ForegroundColor Red }
    Invoke-Native -Exe 'git' -Arguments @('reset', '-q') -AllowFail -Quiet | Out-Null
    throw '.gitignore değiştirilmiş olabilir. Dosyaları indeksten çıkardım; .gitignore dosyasını düzeltip yeniden çalıştır.'
}

# 2) LFS'e girmeyen büyük dosyalar (GitHub 100 MB üstünü reddeder)
$MaxPlainBytes = [int64]$MaxPlainFileMB * 1MB
$TooBig = @()
foreach ($Path in $Staged) {
    $FullPath = Join-Path $RepoRoot $Path
    if (-not (Test-Path -LiteralPath $FullPath -PathType Leaf)) { continue }
    if ((Get-Item -LiteralPath $FullPath).Length -le $MaxPlainBytes) { continue }

    $Attr = (Invoke-Native -Exe 'git' -Arguments @('check-attr', 'filter', '--', $Path) -Quiet).Output
    if ($Attr -notmatch 'filter: lfs') { $TooBig += $Path }
}

if ($TooBig.Count -gt 0) {
    Write-Host "    $MaxPlainFileMB MB'tan büyük ve Git LFS'e girmeyen dosyalar:" -ForegroundColor Red
    foreach ($Path in $TooBig) { Write-Host "      $Path" -ForegroundColor Red }
    Invoke-Native -Exe 'git' -Arguments @('reset', '-q') -AllowFail -Quiet | Out-Null
    throw 'Bu uzantıları .gitattributes dosyasına LFS satırı olarak ekle, sonra yeniden çalıştır.'
}

Write-Host "    $($Staged.Count) değişiklik denetlendi, sorun yok."

# -----------------------------------------------------------------------------
Write-Step 'Commit'

if ($Staged.Count -gt 0) {
    Invoke-Native -Exe 'git' -Arguments @('commit', '-m', $CommitMessage) -Quiet | Out-Null
    Write-Host "    Commit atıldı: $CommitMessage"
}
else {
    Write-Host '    Yeni değişiklik yok; commit atlanıyor.'
}

$HeadCheck = Invoke-Native -Exe 'git' -Arguments @('rev-parse', '--verify', 'HEAD') -AllowFail -Quiet
if ($HeadCheck.Code -ne 0) {
    throw 'Depoda hiç commit yok ve eklenecek dosya bulunamadı. Proje dosyaları bu klasörde mi?'
}
Invoke-Native -Exe 'git' -Arguments @('branch', '-M', $Branch) -Quiet | Out-Null

# -----------------------------------------------------------------------------
Write-Step 'GitHub deposu'

$Owner = (Invoke-Native -Exe 'gh' -Arguments @('api', 'user', '--jq', '.login') -Quiet).Output.Trim()
if (-not $Owner) {
    throw 'GitHub kullanıcı adı okunamadı. gh auth status çıktısını denetle.'
}
$FullName = "$Owner/$RepoName"

$ViewCheck = Invoke-Native -Exe 'gh' -Arguments @('repo', 'view', $FullName, '--json', 'visibility', '--jq', '.visibility') -AllowFail -Quiet
if ($ViewCheck.Code -eq 0) {
    Write-Host "    $FullName zaten var (görünürlük: $($ViewCheck.Output.Trim())). Ona bağlanılıyor."
}
else {
    Write-Host "    $FullName bulunamadı; '$Visibility' olarak oluşturuluyor."
    Invoke-Native -Exe 'gh' -Arguments @('repo', 'create', $FullName, "--$Visibility", '--description', 'EGE Bodycam - Unreal Engine 5 taktik bodycam FPS') | Out-Null
}

# git'in push sırasında gh oturumunu kullanması için
Invoke-Native -Exe 'gh' -Arguments @('auth', 'setup-git') -Quiet | Out-Null

$RemoteUrl = "https://github.com/$Owner/$RepoName.git"
$RemoteCheck = Invoke-Native -Exe 'git' -Arguments @('remote', 'get-url', $RemoteName) -AllowFail -Quiet
if ($RemoteCheck.Code -eq 0) {
    Invoke-Native -Exe 'git' -Arguments @('remote', 'set-url', $RemoteName, $RemoteUrl) -Quiet | Out-Null
}
else {
    Invoke-Native -Exe 'git' -Arguments @('remote', 'add', $RemoteName, $RemoteUrl) -Quiet | Out-Null
}
Write-Host "    Uzak '$RemoteName' -> $RemoteUrl"

# -----------------------------------------------------------------------------
Write-Step 'Push'

$RemoteHeads = (Invoke-Native -Exe 'git' -Arguments @('ls-remote', '--heads', $RemoteName, $Branch) -Quiet).Output
if ($RemoteHeads -match 'refs/heads/') {
    Invoke-Native -Exe 'git' -Arguments @('fetch', $RemoteName, $Branch) -Quiet | Out-Null

    $RemoteRef = "$RemoteName/$Branch"
    $IsAncestor = Invoke-Native -Exe 'git' -Arguments @('merge-base', '--is-ancestor', $RemoteRef, 'HEAD') -AllowFail -Quiet
    if ($IsAncestor.Code -ne 0) {
        if (-not $MergeRemote) {
            throw "Uzak depoda bu bilgisayarda olmayan commit'ler var. Birleştirmek için:  .\Tools\InitRepo.ps1 -MergeRemote   (zorla push yapılmaz)"
        }
        Write-Host '    Uzak geçmiş yerel geçmişle birleştiriliyor.'
        Invoke-Native -Exe 'git' -Arguments @('merge', $RemoteRef, '--allow-unrelated-histories', '-m', "Uzak $Branch dali ile birlestirme") | Out-Null
    }
}

Invoke-Native -Exe 'git' -Arguments @('push', '-u', $RemoteName, $Branch) | Out-Null

Write-Host ''
Write-Host "Tamam. Depo: https://github.com/$Owner/$RepoName" -ForegroundColor Green
Write-Host "Sonraki değişikliklerde:  git add -A ;  git commit -m ""mesaj"" ;  git push"
