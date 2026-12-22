# Faz 4 — Yapılanlar ve denetim listesi

- **Tarih:** 22 Aralık 2026
- **Kapsam:** Serbest nişan, prosedürel silah kinematiği, duruşlar, duvara yaklaşma, fiziksel mermi, delme ve sekme, geri tepme, kovan, şarjör yönetimi, fener, lazer.
- **Durum:** Unreal Engine ile derlenmedi, editörde çalıştırılmadı, Python betikleri çalıştırılmadı.

## Eklenen ve değişen dosyalar

| Dosya | İçerik |
|---|---|
| `Source/EGEBodycam/Ballistics/EGEBallisticsTypes.h` | `FEGEAmmoSpec` (kütle, çap, hız, Cd, delme çarpanı), `FEGESurfaceBallistics`, çarpma ve yakın geçiş kayıtları. |
| `Ballistics/EGEBallisticsSettings.h/.cpp` | `UDeveloperSettings` "EGE Ballistics": ortam sabitleri, benzetim sınırları, 14 yüzeyin tepki tablosu. |
| `Ballistics/EGEBulletTarget.h` | Yerel arayüz: isabeti kendisi değerlendiren hedefler (Faz 5'te canlılar, Faz 7'de cam). |
| `Ballistics/EGEProjectileSubsystem.h/.cpp` | Tüm mermileri benzeten `UTickableWorldSubsystem`: hava direnci, yerçekimi, tarama, sekme, kalınlık ölçerek delme, momentum aktarımı, yakın geçiş olayı, çalışma anı fiziksel materyalleri. |
| `Weapons/EGEWeaponTypes.h` | Duruş, atış seçici, silah işi, şarjör tahmini enum'ları; `FEGEWeaponPose`. |
| `Weapons/EGEWeaponData.h/.cpp` | `UDataAsset`: silahın bütün sayıları. Varsayılanlar 5.56 mm karabina. |
| `Weapons/EGEWeaponSettings.h` | `UDeveloperSettings` "EGE Weapons": oyuncunun silah verisi, şarjör kontrolü yazısı. |
| `Weapons/EGEWeaponComponent.h/.cpp` | Silahın kendisi: serbest nişan, yaylı kinematik, salınım, duvar, atış, geri tepme, şarjör, fener, lazer, namlu alevi. |
| `Weapons/EGEEjectedProp.h/.cpp` | Fizikle düşen kovan ve bırakılan şarjör; yere çarpınca gürültü bildirir. |
| `Environment/EGESurfaceBlock.h/.cpp` | Yüzey türü taşıyan kutu; gri kutu haritaların yapı taşı. |
| `Core/EGEEngineAssets.h` | Motorla gelen yer tutucu mesh'lerin yolları (tek yerde). |
| `Camera/EGEBodycamComponent.h` | `GetPoseOffset()`: silah eğilmeyi kamerayla birlikte izler. |
| `UI/EGEBodycamOverlayWidget.h/.cpp` | Şarjör kontrolünden sonra ekranın altında geçici yazı. |
| `Input/EGEInputSettings.h`, `EGEInputSubsystem.h/.cpp` | Yedi yeni eylem ve tuş. |
| `Character/EGECharacter.h/.cpp` | Silah bileşeni; bakış girdisi önce silaha gider. |
| `Interaction/EGEDoor.h/.cpp` | Kanat ahşap yüzey türü taşır: mermi kapıyı deler. |
| `Tools/Editor/build_dev_map.py` | Atış alanı: alçıpan, ahşap, sac, beton levhalar ve beton arka duvar. |

## Tuşlar

| Eylem | Varsayılan | Davranış |
|---|---|---|
| Ateş | Sol tık | Seçiciye göre tek ya da seri. Silah inikse önce kalkar. |
| Nişan (ADS) | Sağ tık | Basılı tutulur. Serbest alan daralır, salınım azalır. |
| Şarjör | `R` | Kısa basış: taktik değişim (3.2 sn, şarjör yelekte kalır). Çift basış: hızlı değişim (2.1 sn, şarjör ve içindekiler yere düşer). Basılı tutma: şarjör kontrolü. |
| Silahı indir / kaldır | `X` | Alçak hazır. Koşarken kendiliğinden iner. |
| Atış seçici | `B` | Emniyet → tek → seri. |
| Fener | `T` | |
| Lazer | `L` | |

## Tasarım kararları

1. **Mermi namludan çıkar, ekranın ortasından değil.** Nişangâh yok; isabet, silahın o anda (yay gecikmesi, salınım ve geri tepmeyle birlikte) baktığı yöndedir. Benzetim silahın kökünden başlar, böylece namlu ince bir duvarın öbür yanına geçse bile mermi o duvara çarpar.
2. **Serbest nişan iki katmanlı.** Bakış girdisi önce `AimOffset`'i değiştirir; serbest alanın (nişansız ±14° × ±9°, nişanda ±2° × ±1.5°) dışına taşan bölüm denetleyiciye gider. Nişana geçerken alan daralır, taşan açı kameraya aktarılır: silah dünyada aynı noktaya bakmayı sürdürür, kamera ona döner.
3. **Silahın ağırlığı iki yaydan gelir** (konum 4.2 Hz, dönüş 5.5 Hz). Poz değişimi, nişan hareketi ve geri tepme aynı yaylardan geçer; ayrı animasyon yok.
4. **Geri tepmenin kalıcı ve geçici bölümü ayrı.** Her atış `AimOffset`'i yukarı ve rastgele yana iter (oyuncu fareyle dengeler); yay darbesi namluyu zıplatır ve geri döner; gövde kamerası ayrıca sarsılır.
5. **"Nişansız ateş" ayrı bir tuş değil.** Nişan tuşu basılı değilken ateş edilirse silah ileri uzatılır (`PointShooting`) ve son atıştan 0.8 sn sonra yüksek hazıra döner.
6. **Gövde kamerası yakınlaştırmaz.** Nişanda görüş açısı değişmez; silah, göğüsteki kameranın üstüne ve ortasına gelir.
7. **Mermiler aktör değil.** Tek bir alt sistemde küçük kayıtlar olarak durur; kare başına mermi başına bir tarama (çarpma varsa zincir).
8. **Delme, kalınlık ölçülerek hesaplanır.** Çarpma noktasının ilerisinden geriye, yalnızca çarpılan bileşene karşı tarama yapılır; çıkış noktası bulunursa kayıp = giriş kaybı + kalınlık × cm başına kayıp. Tarama engelin içinde başlarsa engel fazla kalındır.
9. **Sekme yalnızca dar açıda ve olasılıklı.** Açı daraldıkça olasılık artar; seken mermi enerjisinin bir bölümünü korur ve sapar.
10. **Fiziksel materyal asset'i yok.** Kod tabanlı nesneler (kapı, `AEGESurfaceBlock`) yüzey türünü çalışma anında üretilen `UPhysicalMaterial` ile taşır. Gerçek mesh'ler geldiğinde kendi fiziksel materyalleri kullanılır; kod değişmez.
11. **Lazer ve namlu alevi ışık bileşeni.** Lazer 0.12° yarı açılı spot ışık: yüzeyde nokta, siste çizgi. Efekt asset'i gerekmez.
12. **Şarjör kontrolü sayı vermez.** Altı kademeli kaba bir tahmin ("MAG: ABOUT HALF") 2.5 sn görünür. Bu, oyundaki tek kurgu dışı göstergedir; şarjörü gösteren bir animasyon yapılana kadar yer tutucudur ve **EGE Weapons** ayarlarından kapatılabilir.
13. **Silah görseli yer tutucu.** Mesh atanmamışsa motorun küpü 62 × 5 × 14 cm ölçüsünde kullanılır. Kol ve el yok.

## Doğrulananlar

| Denetim | Sonuç |
|---|---|
| C++ sözdizimi, taklit Unreal başlıklarına karşı (g++ ve clang++) | 21/21 `.cpp` geçti |
| Başlıkta bildirilip gövdesi yazılmamış üye işlev taraması | 178 bildirim, eksik yok |
| Tutarlılık denetimi, Python `py_compile`, PowerShell biçim denetimi | temiz, 3/3, 7/7 |
| Dış balistik (aynı formüller Python'da çalıştırıldı) | 5.56: 100 m'de 809 m/sn, 6.4 cm düşüş. 9 mm: 100 m'de 288 m/sn, 46 cm düşüş. Gerçek değerlerle uyumlu. |
| Delme tablosu (aynı formüller) | 5.56: 12 cm alçıpan, 5 ve 10 cm ahşap, ince sac ve yeleği deler; 20 cm betonu delemez. 9 mm: alçıpan, 5 cm ahşap ve ince sacı deler; 10 cm ahşap, beton ve yelekte durur. |

Taklit başlıklar motorun yerini tutmaz: aşağıdaki listedeki her madde gerçek derlemede yanlış çıkabilir.

## Denetçinin bakması gerekenler

### Derleme

| # | Varsayım | Nerede |
|---|---|---|
| L1 | `UTickableWorldSubsystem`: `Tick`, `GetStatId` (`RETURN_QUICK_DECLARE_CYCLE_STAT(..., STATGROUP_Tickables)`), `DoesSupportWorldType(const EWorldType::Type)` | `EGEProjectileSubsystem.h/.cpp` |
| L2 | `UPrimitiveComponent::LineTraceComponent(FHitResult&, FVector, FVector, const FCollisionQueryParams&)`; `FHitResult::bStartPenetrating`, `Time`, `Distance`, `PhysMaterial`, `BoneName` | aynı |
| L3 | `FCollisionQueryParams(SCENE_QUERY_STAT(Ad), bool)`, `bReturnPhysicalMaterial`, `AddIgnoredActor` | aynı |
| L4 | `FMath::VRandCone`, `GetReflectionVector`, `ClosestPointOnSegment`, `Asin`, `RadiansToDegrees` | aynı |
| L5 | `ENABLE_DRAW_DEBUG`, `DrawDebugLine`, `DrawDebugPoint` Shipping'de de derleniyor | aynı |
| L6 | `NewObject<UPhysicalMaterial>` + `SurfaceType` ataması; `SetPhysMaterialOverride` çalışma anında (hareketsiz bileşende de) etkili | `EGEProjectileSubsystem.cpp`, `EGEDoor.cpp`, `EGESurfaceBlock.cpp` |
| L7 | `UPROPERTY(Config) TMap<TEnumAsByte<EPhysicalSurface>, FEGESurfaceBallistics>`; kurucuda `Add` ile varsayılanlar | `EGEBallisticsSettings.h/.cpp` |
| L8 | UFUNCTION'sız yerel yapılar (`FEGEBulletHit` ...) `USTRUCT` olmadan çok yayınlı temsilcide parametre | `EGEBallisticsTypes.h` |
| L9 | Çalışma anında `NewObject<USpotLightComponent>` + `SetupAttachment` + `RegisterComponent`; `SetIntensityUnits(ELightUnits::Candelas)`, `SetInnerConeAngle`, `SetOuterConeAngle`, `SetAttenuationRadius`, `SetVolumetricScatteringIntensity`, `SetCastShadows` | `EGEWeaponComponent.cpp` |
| L10 | `UPROPERTY(Transient) TObjectPtr<const UEGEWeaponData>`; `GetDefault<UEGEWeaponData>()` veri kaynağı olarak | `EGEWeaponComponent.h/.cpp` |
| L11 | `TSoftObjectPtr<UStaticMesh>::LoadSynchronous()`, `LoadObject<UStaticMesh>(nullptr, yol)`; `inline const TCHAR* const` yol sabitinin `ConstructorHelpers::FObjectFinder`'a verilmesi | `EGEWeaponComponent.cpp`, `EGEEjectedProp.cpp`, `EGEDoor.cpp` |
| L12 | `FMath::Lerp(FVector2D, FVector2D, double)`; `FVector2D` çift duyarlıklı | `EGEWeaponComponent.cpp` |
| L13 | `World->SpawnActor<T>(UClass*, FVector, FRotator, FActorSpawnParameters)`; `ESpawnActorCollisionHandlingMethod::AlwaysSpawn` | aynı |
| L14 | `OnComponentHit.AddUniqueDynamic` imzası; `SetUseCCD`, `SetMassOverrideInKg`, `SetPhysicsAngularVelocityInDegrees`; `UCollisionProfile::PhysicsActor_ProfileName` | `EGEEjectedProp.cpp` |
| L15 | Aynı başlıkta birden çok `UENUM` ve bir `USTRUCT`, `UCLASS` olmadan | `EGEWeaponTypes.h` |
| L16 | `UUserWidget::GetOwningPlayerPawn()` | `EGEBodycamOverlayWidget.cpp` |
| L17 | `AllowedClasses = "/Script/EGEBodycam.EGEWeaponData"` üst verisi `FSoftObjectPath` için | `EGEWeaponSettings.h` |

### Çalışma anı

`L_Dev_Sandbox` haritasında **Play**. Mermi yollarını görmek için: Project Settings → Game → EGE Ballistics → **Debug Draw**.

| # | Sınama | Beklenen | Yanlışsa |
|---|---|---|---|
| M1 | Fareyi az oynat | Silah döner, kamera durur. Kenara gelince kamera dönmeye başlar | Silah ters yöne gidiyorsa `ConsumeLookInput` içindeki işaret; hiç dönmüyorsa `DegreesPerLookUnit` |
| M2 | Fareyi hızla sağa çek | Namlu hareketin gerisinde kalır, sonra oturur | `RotationSpring` |
| M3 | Sağ tık | Silah kameranın üstüne ve ortasına gelir; serbest alan daralır; kamera silahın baktığı yere döner | `AdsPose`, `AdsDeadzone`, `UpdateDeadzone` |
| M4 | Sol tık (tek) | Bir atış; namlu alevi odayı aydınlatır; kamera sarsılır; namlu kalkık kalır; sağdan kovan düşer | Kovan yoksa `EjectCasing`; alev yoksa `MuzzleFlashIntensity` |
| M5 | `B`, sonra sol tık basılı | Seri atış; namlu tırmanır, kamera da yukarı döner | `ClimbPerShot`, `RoundsPerMinute` |
| M6 | `X`, sonra sol tık | Silah iner; tetikte önce kalkar, sonra atar | `RaiseSpeed`, `FireReadyAlpha` |
| M7 | `Sol Shift` ile koş | Silah iner; koşarken ateş edilmez | `IsSprinting` |
| M8 | Duvara yürü | Silah geri çekilir ve yukarı döner; dibindeyken ateş edilmez | `ClearanceLength`, `RetractionBlocksFire`; hiç tepki yoksa `WeaponClearance` kanalı |
| M9 | Atış alanında (başlangıcın arkası) alçıpan, ahşap ve sac levhaya ateş et | Mermi levhayı deler, arkadaki beton duvarda durur (Debug Draw: kırmızı noktalar) | `EGE Ballistics` yüzey tablosu; levha delinmiyorsa L6 |
| M10 | Beton levhaya ateş et | Mermi levhada durur | aynı |
| M11 | Beton zemine çok dar açıyla ateş et | Mermilerin bir bölümü seker | `RicochetMaxAngle`, `RicochetChance` |
| M12 | Oda kapısını kapat, kapıya ateş et | Mermi kapıyı deler | `PanelSurface` |
| M13 | `R` kısa bas | 0.3 sn sonra silah yana yatar; 3.2 sn ateş edilmez | `DoubleTapWindow`, `TacticalReloadTime` |
| M14 | `R` iki kez hızlı bas | Şarjör yere düşer; 2.1 sn | `FastReloadTime`; şarjör düşmüyorsa `DropMagazine` |
| M15 | Birkaç atıştan sonra `R` basılı tut | 1.8 sn sonra ekranın altında "MAG: NEARLY FULL" | `MagazineCheckHoldTime`; yazı yoksa `RefreshMagazineCheck` |
| M16 | 31 atış yap | 31. atıştan sonra tetik boş düşer | fişek yatağı mantığı (`FireShot`) |
| M17 | Karanlık odada `T` | Koni biçiminde ışık; sisli alanda huzme görünür | `FlashlightIntensity`, `FlashlightVolumetricScattering` |
| M18 | `L` | Namlunun baktığı yüzeyde kırmızı nokta; nokta mermi isabetiyle örtüşür | `LaserIntensity`, `LaserConeAngle`; nokta görünmüyorsa şiddeti artır |
| M19 | `E` ile eğilirken silaha bak | Silah kamerayla birlikte yana kayar | `GetPoseOffset` |
| M20 | 30 mermiyi seri at, `stat unit` | Kare süresi belirgin biçimde uzamaz | Kovan sayısı: `AEGEEjectedProp::Lifetime` |

### Python (editör)

| # | Varsayım |
|---|---|
| N1 | `unreal.PhysicalSurface.SURFACE_TYPE1` ... adları; `set_editor_property("surface", ...)` ve `("block_size", unreal.Vector)` |
| N2 | `AEGESurfaceBlock` için `set_editor_property` sonrası `OnConstruction` yeniden çalışıp ölçeği güncelliyor |

Düzeltmeler `Docs/Faz4-Denetim-Notlari.md` dosyasına yazılır.

## Bu fazda yapılmayanlar

- **Ses ve görsel efekt:** silah sesi, isabet tozu, mermi deliği izi yok. Olaylar hazır (`OnFired`, `OnBulletImpact`, `OnBulletFlyby`); ses Faz 6'da bağlanır.
- **Hasar:** mermi bir karaktere çarptığında `IEGEBulletTarget` aranır; karakter bunu Faz 5'te uygular. Bu fazda karakter kapsülü mermiyi beton gibi durdurur.
- **Silah, kol ve şarjör mesh'i; animasyon:** yer tutucu küp.
- **Küçük fizik parçaları:** 1 cm çapındaki kovan Chaos'ta kararsız davranabilir (zeminden geçme, titreme). CCD açık; sorun çıkarsa `CasingSize` büyütülür.
- **İkinci silah, tabanca, silah değiştirme.**
