# Faz 2 — Yapılanlar ve denetim listesi

- **Tarih:** 22 Aralık 2026
- **Kapsam:** Gövde kamerası (lens, pozlama, sarsıntı, ekran damgası).
- **Durum:** Unreal Engine ile derlenmedi, editörde çalıştırılmadı, Python betikleri çalıştırılmadı.

## Eklenen ve değişen dosyalar

| Dosya | İçerik |
|---|---|
| `Shaders/EGEBodycamLens.ush` | HLSL lens modeli: fıçı distorsiyonu, kenarda renk sapması, unsharp mask, vinyet, pozlamaya bağlı kum. |
| `Source/EGEBodycam/Camera/EGESpring.h` | Alt adımlı yay-sönümleyici (`FEGESpringSettings`, `FEGEVectorSpring`). |
| `Camera/EGECameraMotionComponent.h/.cpp` | Adım fazı, ayak basışı darbeleri, nefes, Perlin titreşimi, iniş ve şok darbeleri. |
| `Camera/EGEBodycamSettings.h` | `UDeveloperSettings`: lens materyali ve gövde mesh'i yolları, soket/kemik adları, damga metinleri. |
| `Camera/EGEBodycamComponent.h/.cpp` | Kamerayı sokete bağlar; FOV, pozlama, lens materyali (MID); sarsıntıyı `AddAdditiveOffset` ile uygular. |
| `UI/EGEBodycamOverlayWidget.h/.cpp` | Ağacı C++ ile kurulan `UUserWidget`: REC noktası, pil, zaman damgası, birim, kamera kimliği. |
| `Character/EGECharacter.h/.cpp` | İki yeni bileşen; `BeginPlay`'de gövde mesh'ini ayarlardan yükler. |
| `Core/EGEPlayerController.h/.cpp` | `BeginPlay`'de damgayı oluşturur (render yoksa atlar). |
| `Config/DefaultEngine.ini` | `[/Script/Engine.Engine] NearClipPlane=3.0` |
| `Tools/Editor/build_lens_material.py` | `M_BodycamLens` materyalini `MaterialEditingLibrary` ile üretir. |
| `Tools/Editor/build_content.py` | Tüm üreticileri tek editör oturumunda çalıştıran giriş betiği. |
| `Tools/Editor/build_dev_map.py` | Modüle çevrildi (`build()`); kendi başına editörü kapatmıyor. |
| `Tools/Bootstrap.ps1` | 3. adım artık `build_content.py` çalıştırır ve iki asset'i bekler. |

## Tasarım kararları

1. **Sarsıntı `CameraShake` asset'i değil, bileşen.** İki yay + bir titreşim değeri; tüm darbeler aynı fiziksel modele girer. Faz 4'te geri tepme `AddRotationImpulse`, Faz 3'te kapı kırma `AddShock` çağıracak.
2. **Sarsıntı kameraya `AddAdditiveOffset` ile uygulanır.** Kamera dönüşünü denetleyiciden almaya devam eder (`bUsePawnControlRotation`); sarsıntı kamera yerel uzayında eklenir, nişan yönünü bozmaz.
3. **"Kısa süreli parlayıp oturma" ayrı bir efekt değil.** Histogram tabanlı otomatik pozlamanın gecikmesi bunu kendiliğinden üretir: karanlıktan aydınlığa dönünce sahne, pozlama yetişene kadar patlak görünür. Hızlar `Exposure.SpeedUp / SpeedDown` ile ayarlanır.
4. **Kum CPU'dan değil, shader'dan sürülür.** Materyal `EyeAdaptation` düğümünden pozlama çarpanını okur ve EV100'e çevirir; sahne karardıkça kum artar.
5. **Lens ton eşlemeden sonra çalışır.** Distorsiyon, renk sapması ve kum son görüntünün üstüne biner; sensör ve kodlayıcı kusurları gibi davranır.
6. **Damga lensten etkilenmez.** Gerçek gövde kameraları damgayı görüntü işlendikten sonra basar.
7. **Widget Blueprint ve materyal elle kurulmaz.** Damga ağacı `RebuildWidget` içinde, materyal Python betiğiyle üretilir.
8. **Gövde mesh'i Blueprint ile değil, ayarla atanır.** `DefaultGame.ini` metin olduğu için asset yolu kodla ya da elle yazılabilir.

## Doğrulananlar

| Denetim | Sonuç |
|---|---|
| C++ sözdizimi, taklit Unreal başlıklarına karşı (g++ ve clang++) | 10/10 `.cpp` geçti. Denetim gerçek bir hata yakaladı (`FMath::Clamp` içinde `double`/`float` karışımı) ve düzeltildi. |
| Lens parametreleri: Python varsayılanları = C++ varsayılanları = C++ parametre adları = HLSL girdileri | 11 parametre dört yerde aynı |
| HLSL: `EGE_BodycamLens` imzası ile Custom düğümündeki çağrının argüman sayısı | 8 = 8 |
| Python betikleri `py_compile` | 3/3 |
| PowerShell betikleri biçim denetimi | 7/7 |

## Denetçinin bakması gerekenler

### Derleme

| # | Varsayım | Nerede |
|---|---|---|
| E1 | `UCameraComponent::AddAdditiveOffset(const FTransform&, float)` ve `ClearAdditiveOffset()` var ve dışa aktarılıyor | `EGEBodycamComponent.cpp` |
| E2 | `FPostProcessSettings::AddBlendable(UMaterialInstanceDynamic*, float)` derleniyor (`TScriptInterface<IBlendableInterface>` dönüşümü) | aynı |
| E3 | `FPostProcessSettings` alan adları: `AutoExposureMethod` (`AEM_Histogram`), `AutoExposureSpeedUp/Down`, `AutoExposureMinBrightness/MaxBrightness`, `AutoExposureBias`, `MotionBlurAmount`, `BloomIntensity`, `SceneFringeIntensity`, `VignetteIntensity`, `FilmGrainIntensity` ve `bOverride_` karşılıkları | aynı |
| E4 | `USkinnedMeshComponent::GetSkeletalMeshAsset()` / `SetSkeletalMeshAsset()`; `DoesSocketExist()` kemik adları için de `true` döndürüyor | `EGEBodycamComponent.cpp`, `EGECharacter.cpp` |
| E5 | `ACharacter::LandedDelegate` dinamik çok yayınlı ve imzası `(const FHitResult&)` | `EGECameraMotionComponent.cpp` |
| E6 | `FHitResult` → `Engine/HitResult.h` | aynı |
| E7 | `FMath::PerlinNoise1D`, `FMath::RoundToInt32`, `UE_PI`, `UE_KINDA_SMALL_NUMBER` | `EGECameraMotionComponent.cpp`, `EGESpring.h`, `EGEBodycamOverlayWidget.cpp` |
| E8 | UMG: `UWidgetTree::ConstructWidget<T>(UClass*, FName)`, `RootWidget`; `AddChildToCanvas/VerticalBox/HorizontalBox`; slot ve `UTextBlock` ayarlayıcılarının adları | `EGEBodycamOverlayWidget.cpp` |
| E9 | `FCoreStyle::GetDefaultFontStyle("Mono", boyut)` | aynı |
| E10 | `CreateWidget<T>(APlayerController*, UClass*)` yerel (Blueprint'siz) sınıfla çalışıyor; `FApp::CanEverRender()` | `EGEPlayerController.cpp` |
| E11 | `FSoftObjectPath` sınıf içi varsayılanı (`= FSoftObjectPath(TEXT("..."))`) ve `FSoftClassPath::TryLoadClass<UAnimInstance>()` | `EGEBodycamSettings.h`, `EGECharacter.cpp` |
| E12 | `USTRUCT` yalnızca başlıkta (`EGESpring.h`) ve `.cpp`'siz derleniyor | `EGESpring.h` |

### Çalışma anı

| # | Varsayım | Yanlışsa belirti |
|---|---|---|
| F1 | Yerel `UUserWidget` alt sınıfında `RebuildWidget` çağrıldığında `WidgetTree` boş değil | Damga hiç görünmez |
| F2 | Blueprint'siz widget'ta `NativeTick` çağrılıyor | Saat ilerlemez, REC yanıp sönmez |
| F3 | U+25CF (dolu daire) yedek yazı tipinde var | REC noktası yerine boş kutu |
| F4 | `bUsePawnControlRotation` açıkken `AddAdditiveOffset` uygulanıyor | Sarsıntı hiç görünmez |
| F5 | İniş anında `GetVelocity().Z` hâlâ düşüş hızını taşıyor | İniş darbesi yok |
| F6 | `AutoExposureSpeedUp = 4` yaklaşık yarım saniyelik uyum veriyor | Süre hedefin (0.4-0.8 sn) dışında; değeri ayarla |
| F7 | Lens ton eşlemeden sonra çalışırken `EyeAdaptation` düğümü geçerli bir pozlama çarpanı döndürüyor | Kum karanlıkta artmaz ya da hep en yüksekte kalır; `GrainBrightEV / GrainDarkEV` ile düzelt |

### Shader ve materyal

| # | Varsayım |
|---|---|
| G1 | Motor, proje kökündeki `Shaders` klasörünü `/Project` sanal yoluna kendiliğinden bağlıyor |
| G2 | Custom düğümünün `IncludeFilePaths` özelliği `/Project/EGEBodycamLens.ush` dosyasını içeriyor |
| G3 | Post-process materyalinin Custom düğümünde `SceneTextureLookup(UV, 14, true)` ve `ViewportUVToSceneTextureUV(UV, 14)` kullanılabiliyor; 14 = `PPI_PostProcessInput0` |
| G4 | Dahil edilen dosyadaki işlevler bu iki işlevi çağırabiliyor (tanım sırası) |

### Python (editör)

| # | Varsayım |
|---|---|
| H1 | `UnrealEditor-Cmd.exe ... -ExecutePythonScript=... -nullrhi -unattended` betiği çalıştırıyor; `unreal.SystemLibrary.quit_editor()` editörü kapatıyor |
| H2 | `LevelEditorSubsystem.new_level / save_current_level` ve `EditorActorSubsystem.spawn_actor_from_class` arayüzsüz oturumda çalışıyor |
| H3 | `MaterialEditingLibrary`: `create_material_expression`, `connect_material_expressions`, `connect_material_property`, `layout_material_expressions`, `recompile_material` |
| H4 | `unreal.CustomInput` ve `input_name`; `MaterialExpressionCustom` özellikleri: `code`, `output_type`, `inputs`, `include_file_paths`, `description` |
| H5 | Enum adları: `MaterialDomain.MD_POST_PROCESS`, `BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING` (ya da `BL_AFTER_TONEMAPPING`), `SceneTextureId.PPI_POST_PROCESS_INPUT0`, `CustomMaterialOutputType.CMOT_FLOAT3`, `MaterialProperty.MP_EMISSIVE_COLOR`, `AutoExposureMethod.AEM_HISTOGRAM` |
| H6 | Çıkış adları: `ScreenPosition` → `ViewportUV`; `SceneTexture` → `Color`, `Size`, `InvSize` |
| H7 | Sınıf adları: `MaterialExpressionEyeAdaptation`, `MaterialExpressionScreenPosition`, `MaterialExpressionSceneTexture`, `MaterialExpressionTime`, `MaterialExpressionScalarParameter` |
| H8 | Bileşen özellik adları: `atmosphere_sun_light`, `real_time_capture`, `enable_volumetric_fog`, `fog_density`, `volumetric_scattering_intensity`, `unbound`. Yanlış olanlar haritayı bozmaz; betik uyarı yazıp devam eder |

Düzeltmeler `Docs/Faz2-Denetim-Notlari.md` dosyasına yazılır.

## Bu fazda yapılmayanlar

- Gövde mesh'i ve `bodycam_socket`: asset gerektirir; kod hazır, mesh atanınca çalışır.
- Pilin bitmesinin oyuna etkisi: gösterge yalnızca azalır.
- Yorgunluğa bağlı nefes: `SetExertion` hazır, onu besleyecek dayanıklılık sistemi Faz 3'te.
