#Requires -Version 5.1
<#
.SYNOPSIS
    Temiz bir klondan "derleniyor ve doğrulandı" durumuna tek komutla getirir.

.DESCRIPTION
    Sırasıyla:
      1. Ön koşulları denetler; eksik olanları winget ile kurar (Git LFS, GitHub CLI, Windows SDK, Inno Setup).
      2. Unreal Engine kurulumunu ve C++ araç zincirini bulur.
      3. Editör hedefini derler (Build.bat). Çıktı: Saved\EGE\build-editor.log
      4. Kodla üretilen asset'ler (lens materyali, geliştirme haritası) eksikse editörü arayüzsüz açıp
         Tools\Editor\build_content.py ile üretir.
      5. Oyunu arayüzsüz başlatıp [Validation] satırlarını okur.
      6. Sonucu Docs\Yerel-Rapor.md dosyasına yazar.

    İnsan gerektiren adımları (Epic Games girişi ve motor kurulumu, gh auth login, Windows izin
    penceresi) atlamaz, raporlar: bunlar betiğin sonunda tek tek listelenir.

    winget kurulumları '--accept-package-agreements' ile yapılır; yani bu betiği çalıştırmak,
    kurulan paketlerin (Windows SDK, Inno Setup, GitHub CLI, Git LFS) lisans koşullarını kabul
    etmek anlamına gelir. Kurulum istemiyorsan -SkipInstall ver.

    Çıkış kodu: 0 = her şey tamam, 1 = hata var, 2 = yalnızca insan adımı bekleniyor.

.EXAMPLE
    .\Tools\Bootstrap.ps1

.EXAMPLE
    .\Tools\Bootstrap.ps1 -SkipInstall -SkipContent
#>
[CmdletBinding()]
param(
    [switch]$SkipInstall,
    [switch]$SkipBuild,
    [switch]$SkipContent,
    [switch]$SkipValidation,
    # Arayüzsüz editör çalıştırmaları için üst süre sınırı (ilk açılışta shader ve asset taraması uzun sürer)
    [int]$EditorTimeoutMinutes = 45,
    [string]$PreferredSdkVersion = '10.0.26100.0',
    [string]$MinimumSdkVersion = '10.0.22621.0'
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

. "$PSScriptRoot\Common.ps1"

Set-Location -LiteralPath $script:EgeRepoRoot

$script:Results = New-Object System.Collections.Generic.List[object]
$script:HumanSteps = New-Object System.Collections.Generic.List[string]
$script:FailureCount = 0
$script:BuildErrors = @()
$script:ValidationLines = @()

function Add-Result {
    param(
        [Parameter(Mandatory = $true)][string]$Step,
        [Parameter(Mandatory = $true)][ValidateSet('OK', 'KURULDU', 'ATLANDI', 'INSAN', 'HATA')][string]$Status,
        [string]$Detail = ''
    )

    $script:Results.Add([pscustomobject]@{ Step = $Step; Status = $Status; Detail = $Detail })

    $Color = 'Green'
    if ($Status -eq 'ATLANDI') { $Color = 'DarkGray' }
    if ($Status -eq 'INSAN') { $Color = 'Yellow' }
    if ($Status -eq 'HATA') { $Color = 'Red'; $script:FailureCount++ }

    Write-Host ("[{0,-7}] {1}" -f $Status, $Step) -ForegroundColor $Color
    if ($Detail) { Write-Host "          $Detail" -ForegroundColor DarkGray }
}

function Install-EgePackage {
    param(
        [Parameter(Mandatory = $true)][string]$Id,
        [Parameter(Mandatory = $true)][string]$Name
    )

    if ($SkipInstall) { return $false }
    if (-not (Get-Command winget -ErrorAction SilentlyContinue)) {
        Write-Host "    winget bulunamadı; $Name otomatik kurulamıyor." -ForegroundColor Yellow
        return $false
    }

    Write-Host "    $Name kuruluyor (winget: $Id). Windows izin penceresi çıkarsa 'Evet' de."
    $Arguments = @('install', '--id', $Id, '--exact', '--source', 'winget', '--silent',
        '--accept-source-agreements', '--accept-package-agreements', '--disable-interactivity')
    $Result = Invoke-Native -Exe 'winget' -Arguments $Arguments -AllowFail
    Update-EgeSessionPath
    return ($Result.Code -eq 0)
}

# Kurulu Windows 10/11 SDK sürümlerini (küçükten büyüğe) döndürür.
function Get-EgeWindowsSdkVersions {
    $Roots = @()
    $KeyPaths = @(
        'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Microsoft SDKs\Windows\v10.0',
        'HKLM:\SOFTWARE\Microsoft\Microsoft SDKs\Windows\v10.0'
    )
    foreach ($KeyPath in $KeyPaths) {
        try {
            $Key = Get-ItemProperty -LiteralPath $KeyPath -ErrorAction Stop
            $Roots += [string]$Key.InstallationFolder
        }
        catch {
            # Anahtar yoksa SDK bu görünümde kayıtlı değildir; varsayılan klasöre bakılır.
        }
    }
    $Roots += (Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10')

    $Versions = @()
    foreach ($Root in @($Roots | Where-Object { $_ } | Select-Object -Unique)) {
        $Include = Join-Path $Root 'Include'
        if (-not (Test-Path -LiteralPath $Include -PathType Container)) { continue }

        foreach ($Dir in @(Get-ChildItem -LiteralPath $Include -Directory)) {
            $Header = Join-Path $Dir.FullName 'um\windows.h'
            if (($Dir.Name -match '^10\.0\.\d+\.\d+$') -and (Test-Path -LiteralPath $Header -PathType Leaf)) {
                $Versions += $Dir.Name
            }
        }
    }

    return @($Versions | Select-Object -Unique | Sort-Object { [version]$_ })
}

# Kurulu MSVC araç zinciri sürümlerini döndürür (Visual Studio ya da Build Tools).
function Get-EgeMsvcToolsets {
    $VsWhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path -LiteralPath $VsWhere -PathType Leaf)) { return @() }

    $Paths = @(& $VsWhere -all -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)
    $Toolsets = @()
    foreach ($Path in @($Paths | Where-Object { $_ })) {
        $MsvcDir = Join-Path $Path 'VC\Tools\MSVC'
        if (Test-Path -LiteralPath $MsvcDir -PathType Container) {
            $Toolsets += @(Get-ChildItem -LiteralPath $MsvcDir -Directory | ForEach-Object { $_.Name })
        }
    }
    return @($Toolsets | Select-Object -Unique)
}

function Get-EgeLogErrors {
    param(
        [Parameter(Mandatory = $true)][string]$LogFile,
        [int]$Max = 40
    )

    if (-not (Test-Path -LiteralPath $LogFile -PathType Leaf)) { return @() }
    $Pattern = '(\berror [A-Z]+\d+\b|: error:|: fatal error|\bError: |ERROR: )'
    return @(Select-String -LiteralPath $LogFile -Pattern $Pattern -CaseSensitive |
            Select-Object -First $Max |
            ForEach-Object { $_.Line.Trim() })
}

# Editörü arayüzsüz çalıştırır; süre dolarsa sonlandırır. Çıkış kodunu, süre aşımında -1 döndürür.
function Invoke-EgeEditor {
    param(
        [Parameter(Mandatory = $true)][string]$EditorCmd,
        [Parameter(Mandatory = $true)][string]$ArgumentLine,
        [Parameter(Mandatory = $true)][string]$LogFile
    )

    $LogFolder = Split-Path -Parent $LogFile
    if (-not (Test-Path -LiteralPath $LogFolder)) {
        New-Item -ItemType Directory -Path $LogFolder -Force | Out-Null
    }

    $Process = Start-Process -FilePath $EditorCmd -ArgumentList $ArgumentLine -PassThru -NoNewWindow `
        -RedirectStandardOutput $LogFile -RedirectStandardError "$LogFile.err"
    # Tutamaç önbelleğe alınmazsa PowerShell 5.1'de ExitCode boş döner.
    $null = $Process.Handle

    $Finished = $Process.WaitForExit($EditorTimeoutMinutes * 60 * 1000)
    if (-not $Finished) {
        try { $Process.Kill() } catch { Write-Host '    Süre aşımına uğrayan editör sonlandırılamadı.' -ForegroundColor Yellow }
        return -1
    }
    return $Process.ExitCode
}

Write-Host ''
Write-Host 'EGE Bodycam - Bootstrap' -ForegroundColor Cyan
Write-Host "Proje kökü: $($script:EgeRepoRoot)"

# =============================================================================
Write-Step '1. Ön koşullar'

# --- Git ve Git LFS ---
if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
    Add-Result 'Git' 'HATA' 'Git bulunamadı. Kur: winget install --id Git.Git -e'
}
else {
    Add-Result 'Git' 'OK' ((& git --version) -join ' ')

    $Lfs = Invoke-Native -Exe 'git' -Arguments @('lfs', 'version') -AllowFail -Quiet
    if ($Lfs.Code -eq 0) {
        Add-Result 'Git LFS' 'OK'
    }
    elseif (Install-EgePackage -Id 'GitHub.GitLFS' -Name 'Git LFS') {
        Invoke-Native -Exe 'git' -Arguments @('lfs', 'install') -AllowFail -Quiet | Out-Null
        Add-Result 'Git LFS' 'KURULDU'
    }
    else {
        Add-Result 'Git LFS' 'HATA' 'Kurulamadı. Elle: winget install --id GitHub.GitLFS -e'
    }
}

# --- GitHub CLI ---
$GhExe = Find-EgeGh
if ((-not $GhExe) -and (Install-EgePackage -Id 'GitHub.cli' -Name 'GitHub CLI')) {
    $GhExe = Find-EgeGh
    if ($GhExe) { Add-Result 'GitHub CLI' 'KURULDU' }
}
if (-not $GhExe) {
    Add-Result 'GitHub CLI' 'HATA' 'Bulunamadı. Elle: winget install --id GitHub.cli -e'
}
else {
    $Auth = Invoke-Native -Exe $GhExe -Arguments @('auth', 'status') -AllowFail -Quiet
    if ($Auth.Code -eq 0) {
        Invoke-Native -Exe $GhExe -Arguments @('auth', 'setup-git') -AllowFail -Quiet | Out-Null
        Add-Result 'GitHub CLI oturumu' 'OK'
    }
    else {
        Add-Result 'GitHub CLI oturumu' 'INSAN' 'Oturum açık değil; push ve Releases için gerekli.'
        # 'gh auth status' belirteci maskeleyerek yazar; nedenin görülebilmesi için çıktısı günlüğe eklenir.
        foreach ($AuthLine in @($Auth.Output -split "`n")) { Write-Host "          gh: $AuthLine" }
        $script:HumanSteps.Add("Bir terminalde 'gh auth login' çalıştır (GitHub.com > HTTPS > tarayıcıyla giriş).")
    }
}

# --- C++ araç zinciri ---
$Toolsets = @(Get-EgeMsvcToolsets)
$HasToolchain = ($Toolsets.Count -gt 0)
if ($HasToolchain) {
    Add-Result 'MSVC araç zinciri' 'OK' ($Toolsets -join ', ')
}
else {
    Add-Result 'MSVC araç zinciri' 'HATA' "Bulunamadı. Kur: winget install --id Microsoft.VisualStudio.2022.BuildTools -e --override ""--quiet --wait --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"""
}

# --- Windows SDK ---
$Sdks = @(Get-EgeWindowsSdkVersions)
$UsableSdks = @($Sdks | Where-Object { [version]$_ -ge [version]$MinimumSdkVersion })
if ($UsableSdks.Count -gt 0) {
    $SdkDetail = ($UsableSdks -join ', ')
    if ($UsableSdks -notcontains $PreferredSdkVersion) {
        $SdkDetail = "$SdkDetail (tercih edilen $PreferredSdkVersion yok; derleme kurulu olanı kullanır)"
    }
    Add-Result 'Windows SDK' 'OK' $SdkDetail
}
else {
    $SdkId = 'Microsoft.WindowsSDK.' + ($PreferredSdkVersion -replace '\.0$', '')
    if (Install-EgePackage -Id $SdkId -Name "Windows SDK $PreferredSdkVersion") {
        $UsableSdks = @(Get-EgeWindowsSdkVersions | Where-Object { [version]$_ -ge [version]$MinimumSdkVersion })
    }
    if ($UsableSdks.Count -gt 0) {
        Add-Result 'Windows SDK' 'KURULDU' ($UsableSdks -join ', ')
    }
    else {
        Add-Result 'Windows SDK' 'HATA' "Kurulamadı. Elle: winget install --id $SdkId -e"
    }
}
$HasSdk = ($UsableSdks.Count -gt 0)

# --- .NET Framework SDK ---
# Kayıtlı değilse winget ile kurulmaz: kurulum yönetici onayı ister ve gözetimsiz çalışmada onay penceresinde
# süresiz bekler (22 Aralık 2026'da böyle oldu). Bunun yerine süreçle sınırlı bir yer tutucu kullanılır.
$NetFxPackageId = 'Microsoft.DotNet.Framework.DeveloperPack_4'
$NetFxVersion = Get-EgeNetFxSdkVersion
if ($NetFxVersion) {
    Add-Result '.NET Framework SDK' 'OK' $NetFxVersion
}
elseif (Enable-EgeNetFxSdkPlaceholder) {
    Add-Result '.NET Framework SDK' 'OK' "Kayıtlı değil; bu çalıştırma için yer tutucu kullanılıyor (UE_SDKS_ROOT). Kalıcı kurulum: winget install --id $NetFxPackageId -e"
}
else {
    Add-Result '.NET Framework SDK' 'HATA' "Kayıtlı değil ve UE_SDKS_ROOT başka bir yere ayarlı. Kur: winget install --id $NetFxPackageId -e"
}
$HasNetFx = [bool]$NetFxVersion -or ($env:UE_SDKS_ROOT -eq (Get-EgeNetFxSdkPlaceholderRoot))

# --- Inno Setup (yalnızca paketleme için) ---
$Iscc = Find-EgeInnoSetup
if ($Iscc) {
    Add-Result 'Inno Setup' 'OK'
}
elseif ((Install-EgePackage -Id 'JRSoftware.InnoSetup' -Name 'Inno Setup') -and (Find-EgeInnoSetup)) {
    Add-Result 'Inno Setup' 'KURULDU'
}
else {
    Add-Result 'Inno Setup' 'HATA' 'Kurulamadı. Elle: winget install --id JRSoftware.InnoSetup -e  (derlemeyi engellemez, kurulum paketi üretimini engeller)'
}

# --- Unreal Engine ---
$EngineVersion = Get-EgeEngineAssociation
$EngineRoot = Find-EgeEngineRoot -Version $EngineVersion
if ($EngineRoot) {
    Add-Result "Unreal Engine $EngineVersion" 'OK' (Hide-EgeUserPath $EngineRoot)
}
else {
    Add-Result "Unreal Engine $EngineVersion" 'INSAN' 'Kurulu değil; derleme ve paketleme bunu bekliyor.'
    $script:HumanSteps.Add("Epic Games Launcher > Unreal Engine > Library > '+' ile $EngineVersion sürümünü kur (yalnızca Core Components yeter).")
}

$CanBuild = ($null -ne $EngineRoot) -and $HasToolchain -and $HasSdk -and $HasNetFx

# --- Manken paketi ---
# Düşmanların ve rehinenin insan gövdesi ve animasyonları motorun şablon içeriğinden gelir. Depoya konmaz
# (.gitignore: Content altında yalnızca Content\EGE izlenir); her makinede kurulu motordan kopyalanır.
# Yoksa karakterler yer tutucu şekilleriyle çalışır.
$MannequinTarget = Join-Path $script:EgeRepoRoot 'Content\Characters\Mannequins'
if (Test-Path -LiteralPath (Join-Path $MannequinTarget 'Meshes\SKM_Manny_Simple.uasset') -PathType Leaf) {
    Add-Result 'Manken paketi' 'OK'
}
else {
    $MannequinSource = $null
    if ($EngineRoot) { $MannequinSource = Join-Path $EngineRoot 'Templates\TemplateResources\High\Characters\Content\Mannequins' }
    if ($MannequinSource -and (Test-Path -LiteralPath $MannequinSource -PathType Container)) {
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $MannequinTarget) | Out-Null
        Copy-Item -LiteralPath $MannequinSource -Destination $MannequinTarget -Recurse -Force
        Add-Result 'Manken paketi' 'KURULDU' 'Motorun şablon içeriğinden Content\Characters\Mannequins altına kopyalandı (depoya girmez).'
    }
    else {
        Add-Result 'Manken paketi' 'ATLANDI' 'Motorda bulunamadı; karakterler yer tutucu şekillerle görünür.'
    }
}

# =============================================================================
Write-Step '2. Derleme (Development Editor, Win64)'

$BuildSucceeded = $false
$BuildLog = Join-Path $script:EgeLogDir 'build-editor.log'
if ($SkipBuild) {
    Add-Result 'Editör derlemesi' 'ATLANDI' '-SkipBuild verildi.'
}
elseif (-not $CanBuild) {
    Add-Result 'Editör derlemesi' 'ATLANDI' 'Motor, araç zinciri, Windows SDK ya da .NET Framework SDK eksik.'
}
else {
    $BuildBat = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
    $BuildArguments = @("$($script:EgeProjectName)Editor", 'Win64', 'Development', "-Project=$($script:EgeUProject)", '-WaitMutex')
    $BuildCode = Invoke-NativeLogged -Exe $BuildBat -Arguments $BuildArguments -LogFile $BuildLog

    if ($BuildCode -eq 0) {
        $BuildSucceeded = $true
        Add-Result 'Editör derlemesi' 'OK'
    }
    else {
        $script:BuildErrors = @(Get-EgeLogErrors -LogFile $BuildLog)
        Add-Result 'Editör derlemesi' 'HATA' "Çıkış kodu $BuildCode. Tam çıktı: Saved\EGE\build-editor.log"
    }
}

# =============================================================================
Write-Step '3. Kodla üretilen içerik'

$EditorCmd = ''
if ($EngineRoot) { $EditorCmd = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe' }

# Tools\Editor\build_content.py bu dosyaları üretir. Oraya yeni bir üretici eklenince buraya da ekle.
$GeneratedAssets = @(
    'Content\EGE\Camera\M_BodycamLens.uasset',
    'Content\EGE\Audio\SW_Gunshot_Rifle_Close.uasset',
    'Content\EGE\Audio\SW_Rain_Loop.uasset',
    'Content\EGE\Materials\M_Glass.uasset',
    'Content\EGE\Maps\Dev\L_Dev_Sandbox.umap',
    'Content\EGE\Maps\Depot\L_Depot.umap'
)
$MissingAssets = @($GeneratedAssets | Where-Object { -not (Test-Path -LiteralPath (Join-Path $script:EgeRepoRoot $_) -PathType Leaf) })

# Üretici betikler eklemelidir: değiştiklerinde (yeni fazda haritaya kapı eklenmesi gibi) yeniden çalıştırılır.
# Son başarılı çalıştırmadaki betiklerin özeti Saved\EGE\content.stamp dosyasında tutulur.
$ContentStampFile = Join-Path $script:EgeLogDir 'content.stamp'
$ContentScripts = @(Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot 'Editor') -Filter '*.py' -File | Sort-Object Name)
$ContentStamp = ($ContentScripts | ForEach-Object { (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash }) -join '-'
$PreviousStamp = ''
if (Test-Path -LiteralPath $ContentStampFile -PathType Leaf) {
    $PreviousStamp = [string](Get-Content -LiteralPath $ContentStampFile -Raw)
    $PreviousStamp = $PreviousStamp.Trim()
}
$ScriptsChanged = $PreviousStamp -ne $ContentStamp

if ($MissingAssets.Count -eq 0 -and -not $ScriptsChanged) {
    Add-Result 'Kodla üretilen içerik' 'OK' "$($GeneratedAssets.Count) dosyanın hepsi var, üretici betikler değişmemiş."
}
elseif ($SkipContent) {
    Add-Result 'Kodla üretilen içerik' 'ATLANDI' '-SkipContent verildi.'
}
elseif (-not $BuildSucceeded) {
    Add-Result 'Kodla üretilen içerik' 'ATLANDI' 'Derleme başarılı olmadan editör açılamaz.'
}
else {
    $ContentScript = Join-Path $PSScriptRoot 'Editor\build_content.py'
    $ContentLog = Join-Path $script:EgeLogDir 'build-content.log'
    $ContentArguments = "`"$($script:EgeUProject)`" -ExecutePythonScript=`"$ContentScript`" -unattended -nosplash -nopause -nullrhi -stdout -FullStdOutLogOutput"
    $ContentCode = Invoke-EgeEditor -EditorCmd $EditorCmd -ArgumentLine $ContentArguments -LogFile $ContentLog

    $StillMissing = @($GeneratedAssets | Where-Object { -not (Test-Path -LiteralPath (Join-Path $script:EgeRepoRoot $_) -PathType Leaf) })
    $ContentSucceeded = $false
    if (Test-Path -LiteralPath $ContentLog -PathType Leaf) {
        $ContentSucceeded = @(Select-String -LiteralPath $ContentLog -Pattern 'SONUC: tum adimlar tamam' -SimpleMatch).Count -gt 0
    }

    if ($StillMissing.Count -eq 0 -and $ContentSucceeded) {
        Set-Content -LiteralPath $ContentStampFile -Value $ContentStamp -Encoding ASCII
        Add-Result 'Kodla üretilen içerik' 'KURULDU' "Tools\Editor\build_content.py çalıştı: $($MissingAssets.Count) eksik dosya üretildi, var olanlar güncellendi."
    }
    elseif ($StillMissing.Count -eq 0) {
        Add-Result 'Kodla üretilen içerik' 'HATA' "Dosyalar var ama betik başarı satırını yazmadı (çıkış kodu $ContentCode). Çıktı: Saved\EGE\build-content.log"
    }
    elseif ($ContentCode -eq -1) {
        Add-Result 'Kodla üretilen içerik' 'HATA' "Editör $EditorTimeoutMinutes dakikada bitmedi. Çıktı: Saved\EGE\build-content.log"
    }
    else {
        Add-Result 'Kodla üretilen içerik' 'HATA' "Üretilemeyen: $($StillMissing -join ', ') (çıkış kodu $ContentCode). Çıktı: Saved\EGE\build-content.log"
    }
}

# =============================================================================
Write-Step '4. Çalışma anı doğrulaması'

if ($SkipValidation) {
    Add-Result 'Yapılandırma doğrulaması' 'ATLANDI' '-SkipValidation verildi.'
}
elseif (-not $BuildSucceeded) {
    Add-Result 'Yapılandırma doğrulaması' 'ATLANDI' 'Derleme başarılı olmadan oyun başlatılamaz.'
}
else {
    $RunLog = Join-Path $script:EgeLogDir 'validation-run.log'
    $RunArguments = "`"$($script:EgeUProject)`" -game -nullrhi -nosound -unattended -nosplash -ExecCmds=`"quit`" -stdout -FullStdOutLogOutput"
    $RunCode = Invoke-EgeEditor -EditorCmd $EditorCmd -ArgumentLine $RunArguments -LogFile $RunLog

    # Satırlar önce yönlendirilen çıktıda, yoksa motorun kendi log dosyasında aranır.
    $Sources = @($RunLog, (Join-Path $script:EgeRepoRoot "Saved\Logs\$($script:EgeProjectName).log"))
    foreach ($Source in $Sources) {
        if ($script:ValidationLines.Count -gt 0) { break }
        if (Test-Path -LiteralPath $Source -PathType Leaf) {
            $script:ValidationLines = @(Select-String -LiteralPath $Source -Pattern '\[(Validation|Input)\]' | ForEach-Object { $_.Line.Trim() })
        }
    }

    $Passed = @($script:ValidationLines | Where-Object { $_ -match 'Project configuration OK' }).Count -gt 0
    $Failed = @($script:ValidationLines | Where-Object { $_ -match '\[Validation\] FAIL' }).Count
    if ($Passed) {
        Add-Result 'Yapılandırma doğrulaması' 'OK' "$($script:ValidationLines.Count) log satırı okundu. -nullrhi altında bazı render ayarları SKIP görünebilir."
    }
    elseif ($RunCode -eq -1) {
        Add-Result 'Yapılandırma doğrulaması' 'HATA' "Oyun $EditorTimeoutMinutes dakikada kapanmadı. Çıktı: Saved\EGE\validation-run.log"
    }
    else {
        Add-Result 'Yapılandırma doğrulaması' 'HATA' "'Project configuration OK' satırı yok ($Failed FAIL satırı, çıkış kodu $RunCode). Çıktı: Saved\EGE\validation-run.log"
    }
}

# =============================================================================
Write-Step '5. Rapor'

$ReportPath = Join-Path $script:EgeRepoRoot 'Docs\Yerel-Rapor.md'
$Report = New-Object System.Collections.Generic.List[string]
$Report.Add('# Yerel makine raporu')
$Report.Add('')
$Report.Add('Bu dosyayı `Tools\Bootstrap.ps1` üretir ve her çalıştırmada üzerine yazar. Elle düzenleme.')
$Report.Add('')
$Report.Add("- **Tarih:** $(Get-Date -Format 'yyyy-MM-dd HH:mm')")
$Report.Add("- **Commit:** $(Get-EgeGitCommit)")
$Report.Add("- **Hedef motor:** $EngineVersion")
$Report.Add("- **MSVC:** $(if ($Toolsets.Count -gt 0) { $Toolsets -join ', ' } else { 'yok' })")
$Report.Add("- **Windows SDK:** $(if ($UsableSdks.Count -gt 0) { $UsableSdks -join ', ' } else { 'yok' })")
$Report.Add('')
$Report.Add('## Adımlar')
$Report.Add('')
$Report.Add('| Adım | Durum | Ayrıntı |')
$Report.Add('|---|---|---|')
foreach ($Row in $script:Results) {
    $Detail = (Hide-EgeUserPath $Row.Detail).Replace('|', '\|')
    $Report.Add("| $($Row.Step) | $($Row.Status) | $Detail |")
}

if ($script:HumanSteps.Count -gt 0) {
    $Report.Add('')
    $Report.Add('## İnsan gerektiren adımlar')
    $Report.Add('')
    foreach ($Line in $script:HumanSteps) { $Report.Add("- $Line") }
}

if ($script:BuildErrors.Count -gt 0) {
    $Report.Add('')
    $Report.Add("## Derleme hataları (ilk $($script:BuildErrors.Count))")
    $Report.Add('')
    $Report.Add('```')
    foreach ($Line in $script:BuildErrors) { $Report.Add((Hide-EgeUserPath $Line)) }
    $Report.Add('```')
}

if ($script:ValidationLines.Count -gt 0) {
    $Report.Add('')
    $Report.Add('## Doğrulama satırları')
    $Report.Add('')
    $Report.Add('```')
    foreach ($Line in $script:ValidationLines) { $Report.Add((Hide-EgeUserPath $Line)) }
    $Report.Add('```')
}

[System.IO.File]::WriteAllLines($ReportPath, $Report, (New-Object System.Text.UTF8Encoding($false)))
Write-Host '    Docs\Yerel-Rapor.md yazıldı.'

# =============================================================================
Write-Host ''
if ($script:HumanSteps.Count -gt 0) {
    Write-Host 'İnsan gerektiren adımlar:' -ForegroundColor Yellow
    foreach ($Line in $script:HumanSteps) { Write-Host "  - $Line" -ForegroundColor Yellow }
    Write-Host ''
}

if ($script:FailureCount -gt 0) {
    Write-Host "$($script:FailureCount) adım başarısız. Ayrıntı: Docs\Yerel-Rapor.md" -ForegroundColor Red
    exit 1
}
if ($script:HumanSteps.Count -gt 0) {
    Write-Host 'Otomatik adımlar tamam; yukarıdaki insan adımlarından sonra betiği yeniden çalıştır.' -ForegroundColor Yellow
    exit 2
}

Write-Host 'Hazır: proje derlendi ve doğrulandı.' -ForegroundColor Green
exit 0
