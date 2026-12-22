# Faz 1 — Yapılanların tam dökümü ve denetim rehberi

Bu belge iki okuyucu için yazıldı: projenin sahibi ve Faz 1'i denetleyecek ikinci bir araç (Antigravity). Ne yapıldığını, neden öyle yapıldığını, neyin kanıtla doğrulandığını ve **neyin doğrulanmadığını** ayrı ayrı söyler.

- **Tarih:** 22 Aralık 2026
- **Kapsam:** Yalnızca Faz 1 (proje kurulumu, render/girdi/ses ayarları, klasör mimarisi, Git/LFS/GitHub, asset listesi). Faz 2-8'e ait hiçbir kod yazılmadı.
- **Yazıldığı ortam:** Linux tabanlı bir bulut çalışma alanı. Unreal Engine, Visual Studio ve PowerShell **yoktu**. Bu, aşağıdaki "Doğrulanmayanlar" bölümünün nedenidir.
- **Hedef:** Unreal Engine 5.8, Windows, DirectX 12 / SM6.

---

## 1. Özet

49 dosyalık bir proje iskeleti üretildi: bir `.uproject`, üç yapılandırma dosyası, 16 C++ kaynak dosyası (tek runtime modül), üç PowerShell betiği, bir manifest, dört belge, bir README, Git yapılandırması ve `Content/EGE/` klasör iskeleti.

İskelet açıldığında beklenen davranış: proje derlenir, editör Lumen + Nanite + Virtual Shadow Maps + TSR açık halde açılır, Play'e basınca W/A/S/D ve fareyle yürünür, Output Log'a yapılandırmanın doğru yüklendiğini gösteren `[Validation]` satırları düşer.

Bu 49 dosya, proje sahibinin onayıyla `Jdhdsjsj/EGE` deposunun `main` dalına ilk commit olarak gönderildi.

---

## 2. Dosya dosya ne yapıldı

### Proje ve derleme

| Dosya | İçerik |
|---|---|
| `EGEBodycam.uproject` | `EngineAssociation: 5.8`. Tek modül `EGEBodycam` (Runtime). Eklentiler: EnhancedInput, Niagara, Metasound, ModelingToolsEditorMode (yalnızca Editor). |
| `Source/EGEBodycam.Target.cs` | Oyun hedefi. `BuildSettingsVersion.Latest`, `EngineIncludeOrderVersion.Latest`. |
| `Source/EGEBodycamEditor.Target.cs` | Editör hedefi. Aynı ayarlar. |
| `Source/EGEBodycam/EGEBodycam.Build.cs` | `PublicIncludePaths.Add(ModuleDirectory)`. Public: Core, CoreUObject, Engine, InputCore, EnhancedInput, DeveloperSettings, PhysicsCore, GameplayTags. Private: Slate, SlateCore, UMG, AnimGraphRuntime, Niagara, AIModule, GameplayTasks, NavigationSystem, AudioMixer, MetasoundEngine. Faz 1'de fiilen kullanılanlar: Core, CoreUObject, Engine, InputCore, EnhancedInput, DeveloperSettings, PhysicsCore; diğerleri sonraki fazlar için önceden eklendi. |

### C++ (`Source/EGEBodycam/`)

| Dosya | Ne yapar |
|---|---|
| `EGEBodycam.h/.cpp` | `LogEGE` log kategorisi; `IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, …)`. |
| `Core/EGECollision.h` | `EGECollision::` altında 3 trace kanalı sabiti (GameTraceChannel1-3), `EGESurface::` altında 14 fiziksel yüzey sabiti (SurfaceType1-14). Yalnızca başlık. |
| `Core/EGEProjectValidation.h/.cpp` | `EGEValidation::ValidateProjectConfig()`: 9 render cvar'ını, 14 yüzey adını ve 3 kanal adını beklenen değerlerle karşılaştırır, sonucu `LogEGE`'ye yazar, hata sayısını döndürür. Shipping'de boş gövde. |
| `Core/EGEGameInstance.h/.cpp` | `Init()` içinde doğrulamayı çağırır. |
| `Core/EGEGameMode.h/.cpp` | `DefaultPawnClass = AEGECharacter`, `PlayerControllerClass = AEGEPlayerController`, `HUDClass = nullptr`. |
| `Core/EGEPlayerController.h/.cpp` | `SetupInputComponent()` içinde yerel oyuncunun Enhanced Input alt sistemine `IMC_Default`'u ekler. |
| `Input/EGEInputSettings.h` | `UDeveloperSettings` (Config=Game, DefaultConfig). W/S/A/D tuşları (`FKey`), `LookSensitivity` (`FVector2D`), `bInvertLookY`, `DefaultContextPriority`. Yalnızca başlık; `.cpp` yok. |
| `Input/EGEInputSubsystem.h/.cpp` | `ULocalPlayerSubsystem`. `Initialize()` içinde `IA_Move`, `IA_Look` (`UInputAction`, Axis2D) ve `IMC_Default` (`UInputMappingContext`) nesnelerini `NewObject` ile üretir; tuşları ayarlardan okuyup `MapKey` ile bağlar; Negate / Swizzle / Scalar modifier'larını ekler. |
| `Character/EGECharacter.h/.cpp` | `ACharacter`. Kapsüle bağlı, göğüs hizasında (18, 0, 42 cm) `UCameraComponent`. `SetupPlayerInputComponent` içinde Move ve Look eylemlerini bağlar. Mesh yok; Faz 2'de eklenecek. |

### Yapılandırma (`Config/`)

| Dosya | İçerik |
|---|---|
| `DefaultEngine.ini` | Başlangıç haritası ve GameMode/GameInstance sınıfları; Lumen GI + yansıma, donanım RT desteği, Nanite, VSM, TSR, statik ışık kapalı, otomatik pozlama, Local Exposure kapalı; DX12 + yalnızca SM6 (DX11 hedefi kaldırıldı); ses cihazı (48 kHz), 64 ses kanalı; 14 fiziksel yüzey; 3 trace kanalı. Her ayarın gerekçesi `Docs/Faz1-Kurulum.md` ekinde. |
| `DefaultInput.ini` | `EnhancedPlayerInput` ve `EnhancedInputComponent` varsayılan sınıflar; `bEnableLegacyInputScales=True`. |
| `DefaultGame.ini` | Proje kimliği (`ProjectID`, ad, sürüm 0.0.1, GitHub adresi); paketleme: Shipping, Pak + IoStore, ön koşullar dahil, hata ayıklama dosyaları hariç. |

### Git

| Dosya | İçerik |
|---|---|
| `.gitignore` | `Binaries/`, `DerivedDataCache/`, `Intermediate/`, `Saved/` (her derinlikte); `/Build/*` (ikon istisnasıyla); `/Dist/`; IDE dosyaları ve `*.sln`, `*.slnx`. **İçerik beyaz listesi:** `/Content/*` dışlanır, yalnızca `/Content/EGE/` ve `__ExternalActors__/EGE`, `__ExternalObjects__/EGE` geri alınır. |
| `.gitattributes` | Kaynak dosyalar metin; betikler CRLF. Git LFS: `uasset, umap` ve cooked türleri; `fbx, blend, abc, glb, usdz`; `png, jpg, tga, bmp, tif, exr, hdr, psd, dds`; `wav, ogg, mp3, flac`; `mp4, mov, avi, bk2`; `ttf, otf, zip, 7z`. Uzantılar büyük/küçük harf duyarsız yazıldı. `Docs/Media/**` LFS dışı. |
| `.editorconfig` | UTF-8; C++/C# için sekme; `.ps1` için BOM'lu UTF-8 + CRLF. |

### Betikler (`Tools/`)

| Dosya | Ne yapar |
|---|---|
| `Check-Prereqs.ps1` | Salt okunur ortam denetimi: `.uproject`, proje yolu (ASCII dışı karakter, boşluk, uzunluk), disk alanı, kurulu motor sürümleri (`LauncherInstalled.dat`), Visual Studio + MSVC (`vswhere`), git, git-lfs, gh oturumu. |
| `InitRepo.ps1` | Araç ve oturum denetimi → `git init -b main` → `git lfs install` → `git add -A` → yasak yol ve LFS'siz büyük dosya denetimi → commit → depo yoksa `gh repo create`, varsa bağlan → uzak ad `EGE` → uzak dal yerelin atası değilse dur (`-MergeRemote` ile birleştir) → `git push -u EGE main`. Zorla push içermez. |
| `Check-ExternalAssets.ps1` | Manifestteki paketlerin diskte olup olmadığını ve diskteki harici klasörlerin manifestte kayıtlı olup olmadığını denetler. |
| `ExternalAssets.manifest.json` | Harici paket kaydı. `packs` boş; `example` alanı biçimi gösterir. |

### Belgeler

| Dosya | İçerik |
|---|---|
| `README.md` | Özet, durum, Releases bağlantısı, hedef sistem gereksinimleri, kontroller tablosu (faz sütunuyla), geliştirici derleme adımları, harici içerik kuralı, yol haritası. |
| `Docs/Faz1-Kurulum.md` | Ön koşullar, yerleştirme, derleme, 29 editör adımı, Git adımları, doğrulama listesi, sorun giderme, ini ayar tablosu, kaynaklar. |
| `Docs/Asset-Listesi.md` | Megascans arama terimleri (yüzey, 3B, decal, bitki, kusur), Epic'in ücretsiz örnek projeleri, Fab ücretsiz süzgeci için arama terimleri, Fab dışı kaynaklar. |
| `Docs/Mimari.md` | Klasör ağacı ve faz eşlemesi, modül kararı, kod kuralları, asset adlandırma, kanal/yüzey tablosu, harici içerik stratejisi, GitHub sınırları. |
| `Docs/Faz1-Rapor.md` | Bu belge. |

---

## 3. Kararlar ve gerekçeleri

İstenen tariften bilerek ayrılınan noktalar önce:

1. **Enhanced Input ayarı `DefaultEngine.ini`'de değil `DefaultInput.ini`'de.** Motor `[/Script/Engine.InputSettings]` bölümünü Input yapılandırma dosyasından okur.
2. **`Content/External/` yerine beyaz liste.** Fab eklentisi ve Launcher paketleri kendi seçtikleri klasörlere koyar; tek bir klasörü dışlamak yetmez. `Content/EGE/` dışındaki her şey dışlandı. `Content/External/` yine var, ama yalnızca Fab dışı kaynaklar için.
3. **`Build/` dışlandı, tek istisna `Build/Windows/Application.ico`.** İkon derleme çıktısı değil kaynak dosyadır.
4. **Tek runtime modül.** Karakter, silah, hasar ve AI karşılıklı bağımlı; ayırmak döngüsel bağımlılık üretir. Editör modülü ilk editör aracı gerektiğinde eklenecek.
5. **DX11 / SM5 hedefi kaldırıldı.** Nanite ve VSM zaten DX12 ister; DX11 shader'larını cook etmek paketi büyütür.

Diğer kararlar:

6. **Motor 5.8.** 5.9 on iki günlük ve bu projenin kullandığı alanlarda yenilik getirmiyor.
7. **Input Action ve Mapping Context asset değil, kod.** `ULocalPlayerSubsystem` içinde üretilir; tuşlar `UDeveloperSettings`'te, yani metin tabanlı ve Project Settings'te düzenlenebilir.
8. **Yapılandırma denetimi kodda.** ini ile C++ sabitleri (yüzey ve kanal numaraları) elle eşleştirildiği için her açılışta karşılaştırılıp log'a yazılır.
9. **Donanım ray tracing açık.** Tarifte "donanım destekliyorsa HWRT" istendi; `r.Lumen.HardwareRayTracing=True` desteklemeyen kartta kendiliğinden yazılıma düşer. 6 GB VRAM'li kartlarda yazılım Lumen daha uygun olabilir; ölçüm Faz 1 doğrulama adımlarında, kalıcı profil Faz 7'de.
10. **Local Exposure kapalı.** Bodycam sensörü parlak alanı patlatır; Local Exposure bunu yumuşatır ve görüntüyü "oyun" gibi yapar.
11. **Bakış girdisi şablonla aynı.** `AddControllerYawInput/PitchInput` + Negate(Y) + `bEnableLegacyInputScales=True`. Faz 4'te serbest nişan kendi ölçeğini getirecek.
12. **C++ içindeki `TEXT()` ve `UPROPERTY` metinleri ASCII; ini yorumları ASCII.** Türkçe yalnızca C++/C# yorumlarında ve belgelerde.
13. **PowerShell dosyaları BOM'lu UTF-8.** Windows PowerShell 5.1 BOM'suz dosyayı ANSI okur.

---

## 4. Doğrulananlar (kanıtıyla)

Hepsi bu belgenin yazıldığı oturumda çalıştırıldı.

| Denetim | Yöntem | Sonuç |
|---|---|---|
| JSON geçerliliği | `.uproject` ve manifest `json.loads` ile ayrıştırıldı | 2/2 geçerli |
| ini sözdizimi | Bölüm başlıkları, bölüm dışı anahtar, tekrar eden düz anahtar, ASCII dışı bayt | 3 dosya temiz |
| ini ↔ C++ yüzey eşleşmesi | `DefaultEngine.ini`, `EGECollision.h` ve doğrulama tablosu regex ile çıkarılıp karşılaştırıldı | 14 tür üçünde de aynı |
| ini ↔ C++ kanal eşleşmesi | Aynı yöntem | 3 kanal üçünde de aynı |
| Doğrulanan cvar'lar ini'de aynı değerde mi | Doğrulama tablosundaki 9 cvar ini'de arandı | 9/9 |
| ini'deki `/Script/EGEBodycam.*` sınıfları | Karşılık gelen başlık dosyası var mı | Var |
| C++ yapısal kontroller | Parantez dengesi, `#pragma once`, `generated.h` son include, sınıf adı = dosya adı, ilk include kendi başlığı, proje içi include yolları, `TODO` yok, `TEXT()` içinde ASCII dışı yok | 9 başlık, 7 cpp temiz |
| C++ sözdizimi | `g++ -std=c++20 -fsyntax-only` ve `clang++ -std=c++20 -fsyntax-only`, **Unreal başlıklarının elle yazılmış taklitlerine** karşı | 7/7 dosya iki derleyicide de geçti |
| Modül adı tutarlılığı | `.uproject`, `Build.cs`, iki `Target.cs`, `IMPLEMENT_PRIMARY_GAME_MODULE` | Hepsinde `EGEBodycam` |
| `.gitignore` | Sahte dosyalarla `git check-ignore` | Dışlanması gereken 21 yolun 21'i dışlandı; izlenmesi gereken 11 yolun 11'i izleniyor |
| `.gitattributes` | `git check-attr filter` | `umap, uasset, WAV, PNG, mp4, fbx, exr` → `lfs`; `Docs/Media/*.png`, `.ico`, `.cpp`, `.ps1`, `.md` → LFS dışı; `.ps1` → `eol=crlf` |
| LFS fiilen çalışıyor mu | Sahte asset'lerle commit, `git lfs ls-files` | 8 ikili dosyanın 8'i LFS'te |
| `InitRepo.ps1` yasak-yol kuralı | Aynı regex, 60 dosyalık stage üzerinde | Yasak yol yok |
| Push akışının Git mantığı | Aynı komut sırası yerel bir bare depoya karşı: boş uzak, tekrar çalıştırma, ayrışmış uzak | Boş uzağa push başarılı; ayrışma algılandı; düz push reddedildi; birleştirme sonrası push başarılı |
| PowerShell biçimi | BOM, CRLF, dizgi ve `$( )` farkındalıklı parantez/tırnak dengesi, `&&` ve `??` yokluğu | 3/3 betik temiz |
| Belgeler | Göreli bağlantılar, kapanmamış kod bloğu | Temiz |
| GitHub deposunun durumu | Depo listesi ve `git ls-remote` | `Jdhdsjsj/EGE` var ve herkese açık; ilk push'tan önce hiç dalı yoktu (boştu) |

"Taklit başlık" denetiminin sınırı: yalnızca kodun kendi içindeki sözdizimi, ad ve `const` tutarlılığını kanıtlar. Unreal API'sinin gerçekten o imzalara sahip olduğunu **kanıtlamaz**; taklitleri de aynı varsayımlarla ben yazdım.

---

## 5. Doğrulanmayanlar

1. **Proje hiçbir Unreal Engine sürümüyle derlenmedi.** Ne UnrealHeaderTool ne MSVC ne bağlayıcı çalıştı.
2. **Editör hiç açılmadı.** ini ayarlarının motorda beklenen etkiyi yaptığı, Project Settings'te doğru göründüğü, editör adımlarındaki menü adlarının 5.8'de birebir aynı olduğu görülmedi.
3. **PowerShell betikleri hiç çalıştırılmadı.** Yalnızca biçim ve denge denetimi yapıldı.
4. **Fab'daki tek tek listeler açılmadı.** `Asset-Listesi.md` içindeki ifadeler arama terimidir; Epic'in örnek projelerinin adları Fab kategori sayfasından, Megascans'in ücretsiz olduğu haberlerden alındı.
5. **Performans ölçülmedi.** README'deki sistem gereksinimleri ve RTX 4050 beklentisi tahmindir.

---

## 6. Denetçinin bakması gereken noktalar

Hafızadan yazılan ve gerçek UE 5.8 başlıklarına karşı kontrol edilmesi gereken varsayımlar, en riskliden başlayarak:

### Derleme ve bağlama

| # | Varsayım | Nerede | Yanlışsa belirti |
|---|---|---|---|
| A1 | `UCollisionProfile::ReturnChannelNameFromContainerIndex(int32) const` dışa aktarılıyor (`ENGINE_API`) | `Core/EGEProjectValidation.cpp` | Bağlayıcı hatası (LNK2019) |
| A2 | `UInputMappingContext::MapKey(const UInputAction*, FKey)` var ve `FEnhancedActionKeyMapping&` döndürüyor | `Input/EGEInputSubsystem.cpp` | Derleme hatası |
| A3 | `UInputModifierNegate::bX/bY/bZ`, `UInputModifierSwizzleAxis::Order` (`EInputAxisSwizzle::YXZ`), `UInputModifierScalar::Scalar` (`FVector`) herkese açık üyeler | aynı dosya | Derleme hatası |
| A4 | `FEnhancedActionKeyMapping::Modifiers`, `TArray<TObjectPtr<UInputModifier>>` | aynı dosya | Derleme hatası |
| A5 | `ULocalPlayer::GetSubsystem<T>() const` üye şablonu | `EGEPlayerController.cpp`, `EGECharacter.cpp` | Derleme hatası |
| A6 | `UPhysicsSettings::Get()`, `PhysicalSurfaces`, `FPhysicalSurfaceName { Type, Name }` → `PhysicsEngine/PhysicsSettings.h` | `EGEProjectValidation.cpp` | Derleme hatası |
| A7 | `EPhysicalSurface` → `Chaos/ChaosEngineInterface.h` (PhysicsCore) | `Core/EGECollision.h` | Include bulunamadı |
| A8 | `FApp::GetGraphicsRHI()` → `Misc/App.h` | `EGEProjectValidation.cpp` | Derleme hatası |
| A9 | `IConsoleVariable::GetInt()` `const` | aynı dosya | Derleme hatası (`const` işaretçi) |
| A10 | `UEnhancedInputLocalPlayerSubsystem::AddMappingContext(const UInputMappingContext*, int32, …)` | `EGEPlayerController.cpp` | Derleme hatası |
| A11 | `.cpp` dosyası olmayan `UCLASS` (`UEGEInputSettings`) için UHT yapıcıyı üretiyor; `FKey` üyelerde sınıf içi varsayılan (`= EKeys::W`) kabul ediliyor | `Input/EGEInputSettings.h` | UHT veya bağlayıcı hatası |
| A12 | `Build.cs` içindeki her modül adı 5.8'de var: AnimGraphRuntime, MetasoundEngine, AudioMixer, NavigationSystem, GameplayTasks, AIModule, Niagara, UMG, DeveloperSettings, PhysicsCore, GameplayTags | `EGEBodycam.Build.cs` | UBT: "Could not find definition for module" |
| A13 | `.uproject` eklenti adları doğru: `Metasound`, `ModelingToolsEditorMode`, `EnhancedInput`, `Niagara` | `EGEBodycam.uproject` | Açılışta "missing plugin" |
| A14 | UBT kaynakları UTF-8 derliyor; yorumlardaki Türkçe karakterler C4819 uyarısı üretmiyor | tüm `.h/.cpp` | Uyarı (hata değil) |

### Çalışma anı

| # | Varsayım | Nerede | Yanlışsa belirti |
|---|---|---|---|
| B1 | `APlayerController::SetupInputComponent()` çağrıldığında `GetLocalPlayer()` geçerli | `EGEPlayerController.cpp` | Log'da `[Input] Enhanced Input is not available`; karakter hareket etmez |
| B2 | `SetupPlayerInputComponent` çağrıldığında `GetController()` geçerli bir `APlayerController` | `EGECharacter.cpp` | Log'da `[Input] Could not bind character input` |
| B3 | Çalışma anında `NewObject` ile üretilen `UInputAction` / `UInputMappingContext` Shipping dahil çalışıyor | `EGEInputSubsystem.cpp` | Girdi yok |
| B4 | Negate(Y) + legacy input scales = fare ileri → yukarı bakış | `EGEInputSubsystem.cpp`, `DefaultInput.ini` | Dikey bakış ters |
| B5 | `FKey` ve `FVector2D` üyeleri `DefaultGame.ini`'ye doğru yazılıp okunuyor | `EGEInputSettings.h` | Project Settings'teki değişiklik kalıcı olmaz |

### Yapılandırma anahtarları

Bilinmeyen bir cvar motor tarafından sessizce yok sayılır; bu yüzden yanlış ad hata vermez, yalnızca etkisiz kalır. Project Settings'te karşılığına bakılarak kontrol edilmeli:

| # | Anahtar | Beklenen karşılık |
|---|---|---|
| C1 | `r.Lumen.TraceMeshSDFs=0` | Software Ray Tracing Mode = Global Tracing |
| C2 | `r.PathTracing=False` | Path Tracing kapalı |
| C3 | `r.DefaultFeature.LocalExposure.HighlightContrastScale / ShadowContrastScale = 1.0` | Local Exposure varsayılanları 1.0 |
| C4 | `r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=True` | 5.8'de hâlâ ayrı bir ayar mı? |
| C5 | `!QualityLevels=ClearArray` + `+QualityLevels=(…MaxChannels=64)` | Audio → Quality altında **tek** satır, 64 |
| C6 | `NumStoppingSources=16` | Audio ayarlarında görünüyor mu |
| C7 | `-D3D11TargetedShaderFormats=PCD3D_SM5` (yeniden ekleme yok) | Windows → D3D11 Targeted Shader Formats boş |
| C8 | `bEnableLegacyInputScales=True` | Input → Enable Legacy Input Scales işaretli |
| C9 | `[/Script/UnrealEd.ProjectPackagingSettings]` anahtarları | Packaging sayfasında Shipping, Pak, IoStore, Include Prerequisites |
| C10 | `+PhysicalSurfaces` ve `+DefaultChannelResponses` satır biçimi | Physics'te 14 yüzey, Collision'da 3 kanal (kod zaten log'a yazar) |

### Betikler ve belgeler

| # | Kontrol |
|---|---|
| D1 | Üç betik Windows PowerShell 5.1'de ayrıştırılıyor ve çalışıyor mu. Hızlı sözdizimi testi: `powershell -NoProfile -Command "[void][scriptblock]::Create((Get-Content -Raw .\Tools\InitRepo.ps1))"` |
| D2 | `Check-Prereqs.ps1`: `LauncherInstalled.dat` yapısı ve `vswhere` çağrısı gerçek makinede doğru sonuç veriyor mu |
| D3 | `InitRepo.ps1`: `Invoke-Native` sarmalayıcısı PS 5.1'de stderr yazan `git`/`gh` komutlarında yanlışlıkla hata fırlatıyor mu |
| D4 | `Faz1-Kurulum.md` içindeki menü ve ayar adları 5.8 editörüyle birebir örtüşüyor mu |

---

## 7. Denetçi için talimat

Bu bölüm, projeyi yerel makinede açabilen ve komut çalıştırabilen bir denetçi (ör. Antigravity) içindir.

**Amaç:** Faz 1 iskeletinin UE 5.8'de derlendiğini ve bölüm 6'daki varsayımların doğru olduğunu kanıtlamak; yanlış olanları en küçük değişiklikle düzeltmek.

**Derleme (Visual Studio açmadan):**

```bat
"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" EGEBodycamEditor Win64 Development -Project="D:\Dev\EGE\EGEBodycam.uproject" -WaitMutex
```

Motor ve proje yollarını makineye göre düzelt. Kurulu motor sürümlerini `.\Tools\Check-Prereqs.ps1` listeler.

**Çalışma anı denetimi (isteğe bağlı, editör arayüzü olmadan):**

```bat
"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\Dev\EGE\EGEBodycam.uproject" -game -nullrhi -unattended -nosplash -ExecCmds="quit" -log
```

Ardından `Saved\Logs\EGEBodycam.log` içinde `[Validation]` ve `[Input]` satırlarına bak. `-nullrhi` nedeniyle `Graphics RHI` satırı DirectX 12 göstermez; bu beklenen bir durumdur. Diğer satırlar `Faz1-Kurulum.md` adım 25'teki listeyle eşleşmeli. `L_Dev_Sandbox` haritası henüz oluşturulmadıysa motor harita bulunamadı uyarısı ya da hatası verebilir; o durumda bu adımı harita oluşturulduktan sonra çalıştır.

**Kurallar:**

1. Yalnızca hatayı düzelt; yeniden yapılandırma, yeniden adlandırma, yeni soyutlama ekleme. Mimari `Docs/Mimari.md` içinde tanımlı.
2. `Config/DefaultEngine.ini` içindeki yüzey veya kanal listesini değiştirirsen `Core/EGECollision.h` ve `Core/EGEProjectValidation.cpp` içindeki tabloları da aynı şekilde değiştir.
3. Yeni modül veya eklenti bağımlılığı ekleme. Bir include eksikse doğru başlığı ekle.
4. `// TODO`, boş gövde, yorum satırına alınmış kod bırakma.
5. `Content/EGE/` dışına asset koyma; `.gitignore` ve `.gitattributes` kurallarını gevşetme.
6. Yaptığın her değişikliği `Docs/Faz1-Denetim-Notlari.md` dosyasına yaz: dosya, satır, eski hali, yeni hali, neden, bölüm 6'daki hangi maddeyle ilgili.
7. Derleme çıktısının son satırlarını ve log'daki `[Validation]` bloğunu aynı dosyaya ekle.

**Bittiğinde:** değişiklikleri commit edip `Jdhdsjsj/EGE` deposuna gönder. Faz 2 o depodaki kodun üstüne yazılacak; böylece denetimde yapılan düzeltmeler sonraki fazda ezilmez.

---

## 8. Araştırma bulguları (22 Aralık 2026 itibarıyla)

Kararların dayandığı, bu oturumda web'den doğrulanan bilgiler:

| Bulgu | Kaynak |
|---|---|
| UE 5.9, 10 Aralık 2026'da yayınlandı; öne çıkanlar Python API'leri, yapay zekâ araçları, deneysel web dışa aktarımı | https://forums.unrealengine.com/t/unreal-engine-5-9-released/2880274 |
| UE 5.8, 23 Haziran 2026'da yayınlandı | https://www.unrealengine.com/news/unreal-engine-5-8-is-now-available |
| UE 5.8: Visual Studio 2022 17.14+ veya Visual Studio 2026 18.0+ | https://dev.epicgames.com/documentation/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine |
| UE 5.8 için önerilen araç zincirleri: MSVC 14.44 (VS 2022) veya 14.50 (VS 2026) | https://forums.unrealengine.com/t/ue-5-8-fails-to-compile-with-visual-studio-2026-hash-map-missing-source-fix/2732357 |
| Lumen proje ayarlarının adları | https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-global-illumination-and-reflections-in-unreal-engine |
| Lumen kalite kademeleri ve Lumen Lite (`sg.GlobalIlluminationQuality 1`, `sg.ReflectionQuality 1`) | https://dev.epicgames.com/documentation/unreal-engine/lumen-performance-guide-for-unreal-engine |
| Megascans kütüphanesinin tamamı Kasım 2026'da ücretsiz oldu | https://quixel.com/news/update-megascans-are-going-free-again |
| Fab eklentisi motorda varsayılan olarak etkin; Window → Fab | https://dev.epicgames.com/documentation/unreal-engine/fab-window-in-unreal-engine |
| 5.8'de Fab penceresinde Megascans'in *My Library*'de görünmemesi (kullanıcı bildirimi) | https://forums.unrealengine.com/t/fab-plugin-issue-with-megascan-assets/2709433 |
| Epic'in ücretsiz örnek projeleri (Game Animation Sample, Lyra Starter Game, City Sample, MetaHumans, Niagara Examples Pack, Content Examples) | https://www.fab.com/category/tutorials-examples |
| Fab Standard License: asset'ler tek başına yeniden dağıtılamaz | https://www.fab.com/cla |
| GitHub Git LFS: ücretsiz planda 10 GiB depolama, ayda 10 GiB indirme | https://docs.github.com/en/billing/concepts/product-billing/git-lfs |
| GitHub Releases: dosya başına 2 GiB sınırı | https://docs.github.com/en/repositories/releasing-projects-on-github/about-releases |

Okunamayan sayfa: UE 5.8 sürüm notları (sayfanın yalnızca başlık bilgisi alınabildi). Bu yüzden 5.8'e özgü ayar adları sürüm notlarından değil, yukarıdaki belge sayfalarından ve genel motor bilgisinden geliyor.

---

## 9. Bu fazda yapılmayanlar

- Faz 2-8'e ait kod (kamera, hareket, silah, hasar, AI, ses, harita, paketleme betikleri).
- `.uasset` / `.umap` dosyaları: harita ve fiziksel materyaller editörde oluşturulacak.
- Kullanıcının bilgisayarına dosya yazma.
- Lisans seçimi.
