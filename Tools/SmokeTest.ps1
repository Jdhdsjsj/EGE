#Requires -Version 5.1
<#
.SYNOPSIS
    Duman testi: oyunu gerçek render ile bir kez çalıştırır, ekran görüntülerini toplar ve çıkış kodunu denetler.

.DESCRIPTION
    Oyun -EGESmoke=<saniye> anahtarıyla başlatılır (bkz. Core/EGEGameInstance): o kadar çalışır, eşit aralıklarla
    ekran görüntüsü alır ve kendiliğinden kapanır. Görüntüler Saved\EGE\Smoke\<Hedef> altına yazılır.

      -Target Editor    Geliştirme ikilisi: UnrealEditor.exe -game (derlenmiş editör modülü gerekir)
      -Target Packaged  Paketlenmiş Shipping ikilisi: Dist\Windows altındaki oyun (önce BuildAndPackage.ps1)

    Çıkış kodu: 0 = oyun 0 koduyla kapandı ve en az bir görüntü yazıldı; 1 = aksi.

.EXAMPLE
    .\Tools\SmokeTest.ps1 -Target Editor -Seconds 120
#>
[CmdletBinding()]
param(
    [ValidateSet('Editor', 'Packaged')]
    [string]$Target = 'Editor',
    [int]$Seconds = 120,
    # Oyuncuyu bu karakterin karşısına taşır ve yakın görüntü (smoke_look.png) alır.
    [ValidateSet('', 'Enemy', 'Hostage')]
    [string]$Look = '',
    [int]$Width = 1280,
    [int]$Height = 720,
    # Oyunun kendiliğinden kapanması için tanınan ek süre (ilk açılışta shader derlemesi uzun sürebilir)
    [int]$GraceSeconds = 240
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

. "$PSScriptRoot\Common.ps1"

Set-Location -LiteralPath $script:EgeRepoRoot

$OutDir = Join-Path $script:EgeLogDir "Smoke\$Target"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
Get-ChildItem -LiteralPath $OutDir -Filter 'smoke_*.png' -ErrorAction SilentlyContinue | Remove-Item -Force

$Common = "-windowed -ResX=$Width -ResY=$Height -unattended -nosplash -EGESmoke=$Seconds -EGESmokeDir=`"$OutDir`""
if ($Look) { $Common = "$Common -EGESmokeLook=$Look" }
if ($Target -eq 'Editor') {
    $EngineRoot = Find-EgeEngineRoot -Version (Get-EgeEngineAssociation)
    if (-not $EngineRoot) { throw 'Unreal Engine bulunamadı.' }
    $Exe = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
    $Log = Join-Path $script:EgeLogDir 'smoke-editor.log'
    $Arguments = "`"$($script:EgeUProject)`" -game $Common -abslog=`"$Log`""
}
else {
    $Binaries = Join-Path $script:EgeRepoRoot "Dist\Windows\$($script:EgeProjectName)\Binaries\Win64"
    $Found = @(Get-ChildItem -LiteralPath $Binaries -Filter '*-Win64-Shipping.exe' -ErrorAction SilentlyContinue)
    if ($Found.Count -eq 0) { throw "Paketlenmiş oyun yok: $Binaries (önce .\Tools\BuildAndPackage.ps1)" }
    $Exe = $Found[0].FullName
    $Arguments = $Common
}

Write-Host "Duman testi ($Target, $Seconds sn): $Exe"
$Started = Get-Date
$Process = Start-Process -FilePath $Exe -ArgumentList $Arguments -PassThru
# Handle önbelleğe alınmazsa süreç bittikten sonra ExitCode boş gelir.
$null = $Process.Handle
$TimedOut = -not $Process.WaitForExit(($Seconds + $GraceSeconds) * 1000)
if ($TimedOut) {
    Write-Host '    Süre doldu; oyun kapatılıyor.' -ForegroundColor Yellow
    Stop-Process -Id $Process.Id -Force -ErrorAction SilentlyContinue
}
$ExitCode = if ($TimedOut) { -1 } else { $Process.ExitCode }
$Elapsed = [int]((Get-Date) - $Started).TotalSeconds
$Shots = @(Get-ChildItem -LiteralPath $OutDir -Filter 'smoke_*.png' -ErrorAction SilentlyContinue)

Write-Host "    Çıkış kodu: $ExitCode  Süre: $Elapsed sn  Görüntü: $($Shots.Count)  Klasör: $OutDir"
if (($ExitCode -eq 0) -and ($Shots.Count -gt 0)) {
    Write-Host 'Duman testi geçti.' -ForegroundColor Green
    exit 0
}
Write-Host 'Duman testi BAŞARISIZ.' -ForegroundColor Red
exit 1
