#Requires -Version 5.1
<#
.SYNOPSIS
    Projeyi Win64 Shipping olarak paketler, kurulum .exe'sini ve portable .zip'i üretir.

.DESCRIPTION
    Sırasıyla:
      1. Dist\Windows klasörünü temizler.
      2. RunUAT BuildCookRun ile derler, cook eder ve Dist\Windows altına arşivler
         (Shipping: tam optimizasyon, hata ayıklama sembolü yok, Pak + IoStore, ön koşullar dahil).
      3. Çıktıyı doğrular (oyun .exe'si, Pak dosyaları, Shipping'de .pdb olmaması).
      4. Inno Setup ile Dist\EGE-Bodycam-vX.Y.Z-Setup.exe üretir.
      5. Dist\EGE-Bodycam-vX.Y.Z-Portable.zip üretir.
      6. SHA-256 özetlerini ve Dist\build-info.json dosyasını yazar.

    Sürüm numarası Config\DefaultGame.ini içindeki ProjectVersion satırından okunur
    (yeni sürüm numarasını Tools\PublishRelease.ps1 yazar).

    Paket 2 GB'a yaklaşırsa kurulum dosyası parçalı üretilir (Setup.exe + Setup-1.bin ...),
    çünkü GitHub Releases dosya başına 2 GiB'tan büyük dosya kabul etmez.

.EXAMPLE
    .\Tools\BuildAndPackage.ps1

.EXAMPLE
    .\Tools\BuildAndPackage.ps1 -SkipInstaller -SkipZip
#>
[CmdletBinding()]
param(
    [ValidateSet('Shipping', 'Development')]
    [string]$Configuration = 'Shipping',
    [switch]$SkipInstaller,
    [switch]$SkipZip
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

. "$PSScriptRoot\Common.ps1"

Set-Location -LiteralPath $script:EgeRepoRoot

$Version = ConvertTo-EgeVersion (Get-EgeProjectVersion)
$DistDir = Join-Path $script:EgeRepoRoot 'Dist'
$StageDir = Join-Path $DistDir 'Windows'
$BaseName = "$($script:EgeProductName)-v$Version"
$SetupExe = Join-Path $DistDir "$BaseName-Setup.exe"
$PortableZip = Join-Path $DistDir "$BaseName-Portable.zip"
$HashFile = Join-Path $DistDir "$BaseName-SHA256.txt"
$InfoFile = Join-Path $DistDir 'build-info.json'
$PackageLog = Join-Path $script:EgeLogDir 'package.log'
$InstallerLog = Join-Path $script:EgeLogDir 'installer.log'

Write-Host ''
Write-Host "EGE Bodycam - paketleme (sürüm $Version, $Configuration)" -ForegroundColor Cyan

# -----------------------------------------------------------------------------
Write-Step '1. Ön denetim'

$EngineVersion = Get-EgeEngineAssociation
$EngineRoot = Find-EgeEngineRoot -Version $EngineVersion
# .NET Framework SDK kayıtlı değilse editör hedefi kurulamaz; ayrıntı: Common.ps1, Enable-EgeNetFxSdkPlaceholder.
if (-not (Get-EgeNetFxSdkVersion)) { $null = Enable-EgeNetFxSdkPlaceholder }
if (-not $EngineRoot) {
    throw "Unreal Engine $EngineVersion kurulu değil. Önce .\Tools\Bootstrap.ps1 çalıştır."
}
$RunUat = Join-Path $EngineRoot 'Engine\Build\BatchFiles\RunUAT.bat'
if (-not (Test-Path -LiteralPath $RunUat -PathType Leaf)) {
    throw "RunUAT.bat bulunamadı: $RunUat"
}

$Iscc = $null
if (-not $SkipInstaller) {
    $Iscc = Find-EgeInnoSetup
    if (-not $Iscc) {
        throw "Inno Setup (ISCC.exe) bulunamadı. Kur: winget install --id JRSoftware.InnoSetup -e   ya da -SkipInstaller ver."
    }
}
Write-Host "    Motor: $EngineRoot"

# -----------------------------------------------------------------------------
Write-Step '2. Çıktı klasörü temizleniyor'

if (-not (Test-Path -LiteralPath $DistDir)) {
    New-Item -ItemType Directory -Path $DistDir -Force | Out-Null
}

# Yanlış bir klasörü silmemek için: hedef, proje kökündeki Dist\Windows olmak zorunda.
$ExpectedStage = [System.IO.Path]::GetFullPath((Join-Path $script:EgeRepoRoot 'Dist\Windows'))
if ([System.IO.Path]::GetFullPath($StageDir) -ne $ExpectedStage) {
    throw "Beklenmeyen çıktı klasörü: $StageDir"
}
if (Test-Path -LiteralPath $StageDir) {
    Remove-Item -LiteralPath $StageDir -Recurse -Force
}

# Bu sürüme ait eski kurulum ve arşiv dosyaları
foreach ($Old in @(Get-ChildItem -LiteralPath $DistDir -File | Where-Object { $_.Name.StartsWith("$BaseName-") })) {
    Remove-Item -LiteralPath $Old.FullName -Force
}
if (Test-Path -LiteralPath $InfoFile) { Remove-Item -LiteralPath $InfoFile -Force }
Write-Host '    Dist\Windows ve bu sürümün eski dosyaları temizlendi.'

# -----------------------------------------------------------------------------
Write-Step '3. Derleme, cook ve arşivleme (RunUAT BuildCookRun)'

$UatArguments = @(
    'BuildCookRun',
    "-project=$($script:EgeUProject)",
    '-noP4',
    '-platform=Win64',
    "-clientconfig=$Configuration",
    '-build',
    '-cook',
    '-stage',
    '-pak',
    '-iostore',
    '-compressed',
    '-prereqs',
    '-archive',
    "-archivedirectory=$DistDir",
    '-utf8output',
    '-unattended',
    '-nosplash'
)
if ($Configuration -eq 'Shipping') { $UatArguments += '-nodebuginfo' }

$Started = Get-Date
$UatCode = Invoke-NativeLogged -Exe $RunUat -Arguments $UatArguments -LogFile $PackageLog
$Minutes = [math]::Round(((Get-Date) - $Started).TotalMinutes, 1)
if ($UatCode -ne 0) {
    throw "Paketleme başarısız oldu (çıkış kodu $UatCode, $Minutes dk). Tam çıktı: Saved\EGE\package.log"
}
Write-Host "    Paketleme $Minutes dakikada tamamlandı."

# -----------------------------------------------------------------------------
Write-Step '4. Çıktı doğrulanıyor'

$LauncherExe = Join-Path $StageDir "$($script:EgeProjectName).exe"
$BinaryName = "$($script:EgeProjectName).exe"
if ($Configuration -eq 'Shipping') { $BinaryName = "$($script:EgeProjectName)-Win64-Shipping.exe" }
$GameBinary = Join-Path $StageDir "$($script:EgeProjectName)\Binaries\Win64\$BinaryName"
$PakDir = Join-Path $StageDir "$($script:EgeProjectName)\Content\Paks"

if (-not (Test-Path -LiteralPath $LauncherExe -PathType Leaf)) { throw "Oyun başlatıcısı yok: $LauncherExe" }
if (-not (Test-Path -LiteralPath $GameBinary -PathType Leaf)) { throw "Oyun ikili dosyası yok: $GameBinary" }
if (-not (Test-Path -LiteralPath $PakDir -PathType Container)) { throw "Pak klasörü yok: $PakDir" }

$Paks = @(Get-ChildItem -LiteralPath $PakDir -File | Where-Object { @('.pak', '.utoc', '.ucas') -contains $_.Extension })
if ($Paks.Count -eq 0) { throw "Pak klasöründe içerik dosyası yok: $PakDir" }

if ($Configuration -eq 'Shipping') {
    $Symbols = @(Get-ChildItem -LiteralPath $StageDir -Recurse -File -Filter '*.pdb')
    if ($Symbols.Count -gt 0) {
        throw "Shipping paketinde $($Symbols.Count) hata ayıklama sembolü (.pdb) var; -nodebuginfo etkisiz kalmış."
    }
}

$StageFiles = @(Get-ChildItem -LiteralPath $StageDir -Recurse -File)
$StageBytes = [int64](($StageFiles | Measure-Object -Property Length -Sum).Sum)
Write-Host "    $($StageFiles.Count) dosya, $(Format-EgeSize $StageBytes). Oyun: Dist\Windows\$($script:EgeProjectName).exe"

$Artifacts = New-Object System.Collections.Generic.List[string]

# -----------------------------------------------------------------------------
Write-Step '5. Kurulum paketi (Inno Setup)'

if ($SkipInstaller) {
    Write-Host '    -SkipInstaller verildi; atlandı.'
}
else {
    $IssFile = Join-Path $PSScriptRoot 'Installer.iss'
    $IsccArguments = @("/DMyAppVersion=$Version", "/DSourceDir=$StageDir", "/DOutputDir=$DistDir")

    # Sıkıştırılmış Pak dosyaları yeniden pek küçülmez; kurulum dosyası paket boyutuna yakın çıkar.
    if ($StageBytes -ge $script:EgeMaxReleaseAssetBytes) {
        $IsccArguments += '/DSpanning=1'
        Write-Host '    Paket 2 GB sınırına yakın: kurulum parçalı üretilecek (Setup.exe + .bin dosyaları).' -ForegroundColor Yellow
    }
    $IsccArguments += $IssFile

    $IsccCode = Invoke-NativeLogged -Exe $Iscc -Arguments $IsccArguments -LogFile $InstallerLog
    if ($IsccCode -ne 0) {
        throw "Inno Setup derlemesi başarısız oldu (çıkış kodu $IsccCode). Tam çıktı: Saved\EGE\installer.log"
    }
    if (-not (Test-Path -LiteralPath $SetupExe -PathType Leaf)) {
        throw "Kurulum dosyası üretilmedi: $SetupExe"
    }

    $Artifacts.Add($SetupExe)
    foreach ($Slice in @(Get-ChildItem -LiteralPath $DistDir -File -Filter "$BaseName-Setup-*.bin")) {
        $Artifacts.Add($Slice.FullName)
    }
}

# -----------------------------------------------------------------------------
Write-Step '6. Portable arşiv'

if ($SkipZip) {
    Write-Host '    -SkipZip verildi; atlandı.'
}
else {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [System.IO.Compression.ZipFile]::CreateFromDirectory(
        $StageDir, $PortableZip, [System.IO.Compression.CompressionLevel]::Fastest, $false)
    $Artifacts.Add($PortableZip)
}

# -----------------------------------------------------------------------------
Write-Step '7. Özetler'

$HashLines = New-Object System.Collections.Generic.List[string]
$ArtifactInfo = @()
$Oversized = @()
foreach ($Path in $Artifacts) {
    $Item = Get-Item -LiteralPath $Path
    $Hash = (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant()
    $HashLines.Add("$Hash  $($Item.Name)")
    $ArtifactInfo += [pscustomobject]@{ name = $Item.Name; bytes = $Item.Length; sha256 = $Hash }
    if ($Item.Length -ge $script:EgeMaxReleaseAssetBytes) { $Oversized += $Item.Name }
    Write-Host ("    {0,-44} {1,10}" -f $Item.Name, (Format-EgeSize $Item.Length))
}

$Utf8 = New-Object System.Text.UTF8Encoding($false)
if ($HashLines.Count -gt 0) {
    [System.IO.File]::WriteAllLines($HashFile, $HashLines, $Utf8)
}

$Info = [pscustomobject]@{
    version       = $Version
    configuration = $Configuration
    commit        = Get-EgeGitCommit
    engine        = $EngineVersion
    builtAt       = (Get-Date).ToString('yyyy-MM-ddTHH:mm:ssK')
    stageFiles    = $StageFiles.Count
    stageBytes    = $StageBytes
    artifacts     = $ArtifactInfo
}
[System.IO.File]::WriteAllText($InfoFile, ($Info | ConvertTo-Json -Depth 4), $Utf8)

Write-Host ''
if ($Oversized.Count -gt 0) {
    Write-Host "Uyarı: şu dosyalar GitHub Releases'ın 2 GiB sınırını aşıyor ve yüklenemez: $($Oversized -join ', ')" -ForegroundColor Yellow
}
Write-Host "Tamam. Çıktılar: Dist\   (yayınlamak için: .\Tools\PublishRelease.ps1 -Version v$Version)" -ForegroundColor Green
