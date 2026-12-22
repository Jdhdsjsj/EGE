; =============================================================================
; EGE Bodycam - Inno Setup kurulum betigi
;
; Elle calistirilmaz; Tools\BuildAndPackage.ps1 su tanimlarla cagirir:
;   ISCC.exe /DMyAppVersion=0.1.0 /DSourceDir=<repo>\Dist\Windows /DOutputDir=<repo>\Dist [/DSpanning=1] Installer.iss
;
; Cikti: EGE-Bodycam-vX.Y.Z-Setup.exe   (Spanning tanimliysa ayrica -Setup-1.bin, -Setup-2.bin ...)
;
; Yorumlar ASCII'dir: Inno Setup, BOM'suz dosyayi sistem kod sayfasiyla okur.
; =============================================================================

#define MyAppName "EGE Bodycam"
#define MyAppPublisher "EGE"
#define MyAppURL "https://github.com/Jdhdsjsj/EGE"
#define MyAppExeName "EGEBodycam.exe"

#ifndef MyAppVersion
  #define MyAppVersion "0.0.0"
#endif
#ifndef SourceDir
  #define SourceDir AddBackslash(SourcePath) + "..\Dist\Windows"
#endif
#ifndef OutputDir
  #define OutputDir AddBackslash(SourcePath) + "..\Dist"
#endif

; Oyunun derlendigi MSVC surumuyle gelen calisma zamani (14.44). Daha eskisi kuruluysa
; paketle gelen Unreal on kosul kurucusu calistirilir.
#ifndef MinVCRuntimeMinor
  #define MinVCRuntimeMinor 44
#endif

#define IconFile AddBackslash(SourcePath) + "..\Build\Windows\Application.ico"

[Setup]
; AppId bu oyuna ozeldir; surumler arasinda DEGISTIRME (guncelleme ve kaldirma buna baglidir).
AppId={{B7E0C6A4-2F5D-4C1B-9A63-7D2E51F4A9C8}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}/issues
AppUpdatesURL={#MyAppURL}/releases
VersionInfoVersion={#MyAppVersion}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
AllowNoIcons=yes
OutputDir={#OutputDir}
OutputBaseFilename=EGE-Bodycam-v{#MyAppVersion}-Setup
; Pak dosyalari zaten sikistirilmis; yuksek seviye yalnizca derleme suresini uzatir.
Compression=lzma2/fast
SolidCompression=no
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.19041
; Program Files'a kurulum ve on kosul kurucusu yonetici yetkisi ister.
PrivilegesRequired=admin
UninstallDisplayName={#MyAppName}
UninstallDisplayIcon={app}\{#MyAppExeName}
#if FileExists(IconFile)
SetupIconFile={#IconFile}
#endif
#ifdef Spanning
; GitHub Releases dosya basina 2 GiB sinirina takilmamak icin parcali cikti.
DiskSpanning=yes
DiskSliceSize=1900000000
SlicesPerDisk=1
#endif

[Languages]
Name: "turkish"; MessagesFile: "compiler:Languages\Turkish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
; Visual C++ calisma zamani eksik ya da eskiyse Unreal'in on kosul kurucusu (VC++ Redistributable icerir).
Filename: "{app}\Engine\Extras\Redist\en-us\UEPrereqSetup_x64.exe"; Parameters: "/quiet /norestart"; StatusMsg: "Visual C++ Redistributable..."; Check: NeedsVCRuntime; Flags: waituntilterminated skipifdoesntexist
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#MyAppName}}"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent

[Code]
const
  VCRuntimeKey = 'SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64';

{ Visual C++ 2015-2022 x64 calisma zamani kurulu ve yeterince yeni mi? }
function IsVCRuntimeCurrent(): Boolean;
var
  Installed, Major, Minor: Cardinal;
begin
  Result := False;
  if not RegQueryDWordValue(HKLM64, VCRuntimeKey, 'Installed', Installed) then
    Exit;
  if Installed <> 1 then
    Exit;
  if not RegQueryDWordValue(HKLM64, VCRuntimeKey, 'Major', Major) then
    Exit;
  if not RegQueryDWordValue(HKLM64, VCRuntimeKey, 'Minor', Minor) then
    Exit;
  Result := (Major > 14) or ((Major = 14) and (Minor >= {#MinVCRuntimeMinor}));
end;

function NeedsVCRuntime(): Boolean;
begin
  Result := not IsVCRuntimeCurrent();
end;
