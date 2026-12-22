# Faz 7 — Yapılanlar ve denetim listesi

- **Tarih:** 22 Aralık 2026
- **Kapsam:** Görev haritası (liman deposu ve idari bina), elektrik panosu, vurulabilir lambalar, kırılabilir cam, rehine, görev akışı, grafik kalitesi varsayılanları.
- **Durum:** Unreal Engine ile derlenmedi, editörde çalıştırılmadı. Haritanın planı bu ortamda çalıştırıldı ve denetlendi.

## Eklenen ve değişen dosyalar

| Dosya | İçerik |
|---|---|
| `Source/EGEBodycam/Environment/EGELightFixture.h/.cpp` | Devreye bağlı lamba; vurulunca patlar. |
| `Environment/EGEGlassPane.h/.cpp` | Kırılabilir cam (`AEGESurfaceBlock` alt sınıfı); görüşü ve sesi kesmez. |
| `Environment/EGEAmbienceActor.h/.cpp` | Haritanın ortamı: yağmur sesi, gece açık hava görüş mesafesi. |
| `AI/EGEEnemyController.h/.cpp` | Görme artık hedefin aydınlık olmasına bağlı (`IsIlluminated`); karanlıkta fark edilmeyen oyuncu sonradan aydınlanırsa yoklamayla yakalanır. |
| `Weapons/EGEWeaponComponent.h` | `GetTimeSinceShot()`. |
| `Environment/EGEEnvironmentSettings.h` | `UDeveloperSettings` "EGE Environment": cam materyali. |
| `Mission/EGEBreakerPanel.h/.cpp` | Şalter: devresindeki bütün lambaları söndürür / yakar. |
| `Mission/EGEHostage.h/.cpp` | Rehine: etkileşimle güvene alınır; vurulabilir. |
| `Mission/EGEMissionZone.h/.cpp` | Giriş eşiği ve çıkış noktası. |
| `Mission/EGEMissionTypes.h`, `EGEMissionSettings.h` | Aşamalar; telsiz altyazıları ve süreler ("EGE Mission"). |
| `Mission/EGEMissionSubsystem.h/.cpp` | Görev akışı: bilgilendirme → giriş → temizlik → rehine → çıkış; başarısızlık; yeniden başlatma. |
| `Core/EGEQuality.cpp` | `ege.Quality <0-3>` konsol komutu. |
| `UI/EGEBodycamOverlayWidget.h/.cpp` | Alt satır artık önce telsiz altyazısını, yoksa şarjör kontrolünü gösterir. |
| `Tools/Editor/depot_plan.py` | Haritanın planı: 179 öğelik liste. Unreal'a bağlı değildir. |
| `Tools/Editor/build_depot_map.py` | Planı `L_Depot` haritasına çevirir; gece atmosferi ekler. |
| `Tools/Editor/build_materials.py` | `M_Glass` materyali. |
| `Config/DefaultEngine.ini` | Oyunun açılış haritası `L_Depot`. |
| `Config/DefaultGame.ini` | `/Game/EGE` her zaman paketlenir; iki harita pişirme listesinde. |
| `Config/DefaultGameUserSettings.ini` | İlk açılış grafik ayarları. |

## Harita

80 × 80 m arazi, gece, yağmur sonrası. Bütün yapı `AEGESurfaceBlock` kutularıdır (gri kutu); her kutu yüzey türü taşır.

| Bölge | İçerik |
|---|---|
| **Giriş** (güney) | Sac çitte 6 m'lik kapı boşluğu. Oyuncu burada başlar; çıkış noktası da burasıdır. |
| **Avlu** | 4 konteyner, 3 beton bariyer, 5 su birikintisi (adım sesi değişir), 3 direk lambası (şalteri yok). 1 şüpheli. |
| **Depo** (35 × 30 m, 7 m yüksek) | Güneyde 5 m'lik açık yük kapısı, doğuda personel kapısı. 4 sac raf sırası, 5 ahşap sandık yığını, camlı ve kapılı köşe ofisi. 5 lamba ("Depot" devresi), şalter personel kapısının içinde. 3 şüpheli. |
| **İdari bina** (20 × 12 m) | **Zemin kat:** batıdan giriş, koridor, üç oda (ortadaki kilitli), pencereler. **Üst kat:** aynı plan; rehine kilitli doğu odasında. **Bodrum:** kilitli bölme kapısının ardında şalter ("Admin" devresi: binanın 12 lambası). İki merdiven (30°): zemin → üst kat, zemin → bodrum. 5 şüpheli. |

Toplam: 124 kutu, 20 lamba, 10 kapı (4'ü kilitli), 7 cam, 2 şalter, 9 şüpheli, 1 rehine, 3 görev bölgesi.

## Görev akışı

| Aşama | Biter | Telsiz |
|---|---|---|
| Bilgilendirme | 7 sn sonra | "ARMED SUSPECTS INSIDE THE DEPOT. ONE HOSTAGE..." |
| Giriş | Oyuncu bir binanın eşiğinden geçince | "YOU ARE CLEAR TO ENTER." |
| Temizlik | Bütün şüpheliler etkisiz (yerde ya da kelepçeli) | "ENTRY MADE. CLEARING." |
| Rehine | Rehine `F` ile güvene alınınca (temizlikten önce de alınabilir) | "LOCATE AND SECURE THE HOSTAGE." |
| Çıkış | Oyuncu giriş kapısına dönünce | "SCENE SECURE. RETURN TO THE ENTRY GATE." |
| Tamamlandı | — | "MISSION COMPLETE. TIME 08:41 ARRESTS 2 SUSPECTS DOWN 7" |

Başarısızlık: oyuncunun bilinci kapanırsa ("OFFICER DOWN") ya da rehine ölürse ("HOSTAGE LOST"). Görev bittikten 12 sn sonra harita yeniden başlar.

Telsiz metinleri ekranın altındaki geçici satırda görünür (altyazı) ve cızırtıyla birlikte gelir; **EGE Mission** ayarlarından kapatılabilir. Konuşmanın kendisi kayıtlı değildir.

## Tasarım kararları

1. **Harita bir listedir.** `depot_plan.py` duvarları, döşemeleri, açıklıkları ve aktörleri sayılarla tarif eder; editör betiği yalnızca yerleştirir. Böylece plan editör olmadan sınanabildi (aşağıda).
2. **Görev haritadan okunur.** Ayrı bir görev tanımı yoktur: çıkış bölgesi varsa görev vardır; şüpheliler ve rehineler sayılır. Geliştirme haritasında alt sistem etkisizdir.
3. **Karanlık bir araçtır.** Düşmanın görmesi ışığa bağlıdır (`AEGEEnemyController::IsIlluminated`): iç mekândaki hedefi ancak yanan bir lambanın ışığındaysa (lambanın etki yarıçapının %80'i içinde ve arada engel yokken), 4.5 m'den yakınsa, hedefin feneri yanıyorsa ya da hedef son 1.5 saniyede ateş ettiyse görür. Açık havada gece haritasında 18 m'ye kadar görür (`AEGEAmbienceActor::OutdoorSightDistance`). Şalteri indirmek ya da lambaları vurmak bu yüzden işe yarar; şalterin sesi ise yakındaki düşmanı çeker. Bu bir yaklaşıklıktır: sahnenin gerçek aydınlığı ölçülmez, el feneri ve namlu alevi dışındaki ışıklar (pencereden sızan avlu ışığı gibi) hesaba katılmaz.
4. **Cam bütün olarak kaybolur.** Parçalanma (Chaos Destruction) asset gerektirir.
5. **Yağmurun görseli yok.** Ses, ıslak zemin yüzeyi, sis ve su birikintileri var; damla efekti asset gerektirir.
6. **Performans hedefi ölçülmedi.** Varsayılanlar "Yüksek" ölçeklenebilirlik ve %67 iç çözünürlüktür (TSR yükseltir). 20 dinamik lambanın 11'i gölgelidir; kare hızı düşükse ilk bakılacak yer burasıdır.

## Doğrulananlar

| Denetim | Sonuç |
|---|---|
| C++ sözdizimi, taklit Unreal başlıklarına karşı (g++ ve clang++) | 36/36 `.cpp` geçti. Denetim bir hata yakaladı (damgada aynı adlı iki değişken) ve düzeltildi. |
| Başlıkta bildirilip gövdesi yazılmamış üye işlev taraması | 324 bildirim, eksik yok |
| **Harita planı bu ortamda çalıştırıldı** | 179 öğe; etiketler benzersiz |
| Çakışma | Kapalı kapı kanatları, camlar ve karakterler hiçbir kutuyla çakışmıyor; her kapının iki ucunda duvar var; her karakterin ayağının altında zemin var |
| Merdivenler | İkisi de 30.0°, uçları kat yüksekliklerinde, önleri yürünebilir |
| **Yürüyerek erişilebilirlik** (20 cm'lik ızgara, kapsül yarıçapı kadar şişirilmiş engeller, kapılar geçit, merdivenler katlar arası bağlantı) | Oyuncunun başlangıcından 15 hedefin 15'ine erişiliyor: 9 şüpheli, rehine, 2 şalter, 3 bölge. Denetim ilk çalıştırmada gerçek bir hata buldu (bodrum merdiveninin alt ucu doğu duvarına 70 cm kalıyordu; bodruma inilemiyordu); merdiven 2 m batıya alındı. |
| Tutarlılık denetimi, Python `py_compile`, PowerShell biçim denetimi | temiz, 8/8, 7/7 |

Erişilebilirlik denetimi bir yaklaşıklıktır: NavMesh'in ve karakter hareketinin gerçek davranışını değil, planın geometrisini sınar.

## Denetçinin bakması gerekenler

### Derleme

| # | Varsayım | Nerede |
|---|---|---|
| T1 | `UBoxComponent::SetBoxExtent`; `USceneComponent::SetUsingAbsoluteScale` | `EGEMissionZone.cpp`, `EGELightFixture.cpp` |
| T2 | Alt sınıf kurucusunda üst sınıfın varsayılan bileşeninin ayarını değiştirmek (`Block->SetMobility`, çarpışma yanıtları); `AEGESurfaceBlock` + `IEGEBulletTarget` çoklu kalıtımı | `EGEGlassPane.h/.cpp` |
| T3 | `UGameUserSettings::GetGameUserSettings()`, `SetOverallScalabilityLevel`, `ApplySettings(false)` | `EGEQuality.cpp` |
| T4 | `FAutoConsoleCommand` + `FConsoleCommandWithArgsDelegate::CreateStatic`; `IConsoleVariable::Set(int32, ECVF_SetByConsole)`; başlığı olmayan `.cpp` | aynı |
| T5 | `UGameplayStatics::OpenLevel(Object, FName)`, `GetCurrentLevelName(Object)`; alt sistemden çağrı | `EGEMissionSubsystem.cpp` |
| T6 | `OnWorldBeginPlay` çağrıldığında haritaya yerleştirilmiş aktörler `TActorIterator` ile bulunabiliyor | aynı |
| T7 | `FString::Printf` içinde `%02d`; `FString::Equals`; `UPROPERTY(Config) FString` uzun varsayılanlarla | `EGEMissionSettings.h`, `EGEMissionSubsystem.cpp` |
| T8 | `ACharacter` alt sınıfında `AutoPossessAI = EAutoPossessAI::Disabled` ve denetleyicisiz karakter | `EGEHostage.cpp` |
| T9 | `Config/DefaultGameUserSettings.ini` içindeki `[ScalabilityGroups]` ilk açılışta uygulanıyor | yapılandırma |
| T10 | `+DirectoriesToAlwaysCook=(Path="/Game/EGE")` ve `+MapsToCook` paketlemede uygulanıyor; ayarlardaki `FSoftObjectPath` ile anılan sesler ve materyaller pakette | `DefaultGame.ini` |

### Çalışma anı

Oyun artık `L_Depot` haritasıyla açılır.

| # | Sınama | Beklenen | Yanlışsa |
|---|---|---|---|
| U1 | Oyunu başlat | Gece; giriş kapısındasın; altta telsiz metni; 7 sn sonra ikinci metin | Metin yoksa `RefreshStatusLine` / `GetCaption`; görev etkisizse çıkış bölgesi üretilmemiş (V2) |
| U2 | `show Navigation` | Avlu, depo, idari binanın üç katı ve merdivenler yeşil | Merdiven yeşil değilse rampa açısı ters (V1); hiç yeşil yoksa Faz 6 S2 |
| U3 | Deponun yük kapısından gir | "ENTRY MADE" | `AEGEMissionZone::Contains` |
| U4 | Depodaki lambalardan birini vur | Patlama sesi; lamba söner, bir daha yanmaz | `AEGELightFixture::ReceiveBulletHit`; mermi lambaya çarpmıyorsa armatürün çarpışması |
| U5 | Depo şalterine `F` | Deponun bütün lambaları söner; yakındaki şüpheli bakmaya gelir | `ApplyToFixtures`; devre adları |
| U6 | Köşe ofisinin camına ateş et | Cam kaybolur, kırılma sesi; mermi içeri geçer | `AEGEGlassPane`; cam opaksa `M_Glass` üretilmemiş (V3) |
| U7 | Camın arkasındaki şüpheliye görün | Seni camın arkasından görür ve ateş eder | Camın `ECC_Visibility` yanıtı |
| U5b | Deponun lambaları sönükken, fener kapalı, ateş etmeden bir şüphelinin görüş alanına 6 m'den gir; sonra feneri yak | Fener kapalıyken fark etmez; yakınca hemen döner ve ateş eder | `IsIlluminated`, `DarkSightDistance`; lambalar yanarken de görmüyorsa `LightVisibilityScale` |
| U8 | İdari binaya gir, merdivenle üst kata ve bodruma in | Karakter merdivende takılmadan yürür | Takılıyorsa `SetWalkableFloorAngle` / rampa kalınlığı |
| U9 | Kilitli kapıları tekmele | İki tekmede açılır | Faz 3 J14 |
| U10 | Bütün şüphelileri etkisiz bırak | "LOCATE AND SECURE THE HOSTAGE" | `GetSuspectCounts`; biri sayılmıyorsa `IsNeutralized` |
| U11 | Rehineye `F` | "HOSTAGE SECURE"; sonra "RETURN TO THE ENTRY GATE" | `AEGEHostage::Interact`; etkileşim kanalı |
| U12 | Giriş kapısına dön | "MISSION COMPLETE" + süre ve sayılar; 12 sn sonra harita yeniden başlar | `OpenLevel` (T5) |
| U13 | Yeni oyunda rehineyi vur | "HOSTAGE LOST" | `AreAllHostagesSecured` |
| U14 | Yeni oyunda vurulup yığıl | "OFFICER DOWN"; kamera yerde kayda devam eder | Faz 5 P6 |
| U15 | Avluda ve içeride dur | Yağmur dışarıda yüksek, içeride kısık | `SetRainIntensity`, Faz 6 R12 |
| U16 | `stat fps`, `stat unit`, `stat gpu`; avluda, depoda ve binada ölç | Sonucu `Docs/Faz7-Denetim-Notlari.md` dosyasına yaz. 60'ın altındaysa sırayla: `ege.Quality 1`; plandaki gölgeli lamba sayısını azalt (`shadows=`); `sg.ResolutionQuality 50` | — |

### Python (editör)

| # | Varsayım |
|---|---|
| V1 | `unreal.Rotator(roll, pitch, yaw)` sırası; pozitif pitch kutunun +X ucunu kaldırır (rampalar buna göre yerleşir); 150° pitch geçerli bir aktör dönüşü |
| V2 | `unreal.EGEMissionZoneType.ENTRY / EXTRACTION`; özellik adları `zone_type`, `half_extent`, `circuit`, `intensity`, `attenuation_radius`, `cast_shadows`, `rain_intensity`, `block_size` |
| V3 | `MaterialFactoryNew` ile materyal; `blend_mode = BLEND_TRANSLUCENT`, `two_sided`; `MaterialExpressionConstant3Vector.constant`, `MaterialExpressionConstant.r`; `MP_BASE_COLOR`, `MP_OPACITY`, `MP_ROUGHNESS` |
| V4 | Editörün Python'u `depot_plan.py`'yi içe aktarıyor; 179 aktörün yerleştirilmesi `-nullrhi` oturumunda makul sürede bitiyor (`Bootstrap.ps1 -EditorTimeoutMinutes`) |
| V5 | `LevelEditorSubsystem.new_level("/Game/EGE/Maps/Depot/L_Depot")` klasör yokken de çalışıyor; aynı oturumda iki harita art arda üretilebiliyor |

Düzeltmeler `Docs/Faz7-Denetim-Notlari.md` dosyasına yazılır.

## Bu fazda yapılmayanlar

- **Fotogerçekçi çevre.** Harita gri kutudur. Megascans / Fab asset'leri editörde, Epic hesabıyla eklenir (`Docs/Asset-Listesi.md`); lisansları ham dosyaların bu depoya konmasına izin vermez.
- **Yağmur ve ıslaklık görseli, mermi izi, kan, toz.**
- **Ana menü, ayar ekranı, duraklatma, kayıt.** Oyun doğrudan göreve açılır; kalite konsoldan ayarlanır.
- **Görev çeşitliliği.** Tek harita, sabit yerleşim.
