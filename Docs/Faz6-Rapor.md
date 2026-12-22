# Faz 6 — Yapılanlar ve denetim listesi

- **Tarih:** 22 Aralık 2026
- **Kapsam:** Düşman karakteri ve yapay zekâsı (algı, siper, kör ateş, kuşatma, bildirim, teslim / sahte teslim), ses alt sistemi (yayılma gecikmesi, mermi çatlaması, yüzeye göre adım, iç / dış mekân, kalp atışı, çınlama), yer tutucu seslerin sentezi.
- **Durum:** Unreal Engine ile derlenmedi, editörde çalıştırılmadı. Ses sentezi bu ortamda çalıştırıldı ve denetlendi.

## Şartnameden iki sapma

Bunlar bilinçli kararlardır ve gerekçeleri aynıdır: proje editör açılmadan, yalnızca metin dosyalarıyla kuruluyor.

1. **Behavior Tree, Blackboard ve EQS asset'i yok.** Bunlar editörde çizilen ikili asset'lerdir; koddan üretilmeleri mümkün ama kırılgandır ve derlemeden sınanamaz. Aynı karar yapısı `AEGEEnemyController` içinde bir durum makinesi olarak, EQS'in işi ise `EGETacticalQuery` içinde NavMesh'e oturtulan nokta sorguları olarak yazıldı. Algı tümüyle motorun **AI Perception** sistemindendir (görme, işitme, hasar). Davranış ağacına geçmek istenirse durumların her biri bir BT görevine, eşiklerin her biri bir Blackboard anahtarına karşılık gelir.
2. **MetaSound kaynağı yok.** MetaSound grafikleri de editör asset'idir. Sesler `Tools/Editor/ege_synth.py` ile sentezlenip SoundWave olarak içe aktarılır; mesafe gecikmesi, çatlama, yüzey seçimi, iç / dış mekân ve tıkanma mantığı `UEGEAudioSubsystem` içinde koddadır. Sesler kayıt değil, gürültü ve sinüs bileşenleridir: **yer tutucudur**.

## Eklenen ve değişen dosyalar

| Dosya | İçerik |
|---|---|
| `Source/EGEBodycam/AI/EGEEnemyTypes.h` | Durum, çatışma işi ve bildirim enum'ları. |
| `AI/EGETacticalQuery.h/.cpp` | Görüş hattı, siper, siper kenarı (peek) ve kuşatma noktası sorguları. |
| `AI/EGEEnemyWeaponComponent.h/.cpp` | Düşmanın silahı: seriler, nişan hatası konisi, şarjör, namlu alevi. Varsayılan 9 mm. |
| `AI/EGEEnemyCharacter.h/.cpp` | Düşman: oyuncuyla aynı hareket ve sağlık bileşeni; yer tutucu gövde; `IEGEBulletTarget`, `IEGEInteractable` (kelepçe). |
| `AI/EGEEnemyController.h/.cpp` | Beyin: AI Perception + fener ve ceset algısı; durum makinesi; karar, moral, ateş, kapı. |
| `Audio/EGEAudioSettings.h/.cpp` | `UDeveloperSettings` "EGE Audio": 29 sesin yolu, 7 ses sınıfı, yayılma, akustik, beden ve ortam ayarları. |
| `Audio/EGEAudioSubsystem.h/.cpp` | Gürültü, isabet ve yakın geçiş olaylarını sese çevirir. |
| `Tools/Editor/ege_synth.py` | 29 sesi saf Python (standart kütüphane) ile sentezler. Unreal'a bağlı değildir. |
| `Tools/Editor/build_audio.py` | Sesleri sentezletir, eksik olanları `Content/EGE/Audio` altına SoundWave olarak içe aktarır. |
| `Tools/Editor/build_dev_map.py` | NavMesh sınır hacmi ve üç düşman. |
| `Tools/Editor/build_content.py`, `Tools/Bootstrap.ps1` | Ses adımı ve beklenen ses asset'leri. |
| `Config/DefaultEngine.ini` | NavMesh çalışma anında üretilir (`RuntimeGeneration=Dynamic`); piyonlar görme kaynağı olarak kaydedilir. |
| `Interaction/EGEDoor.cpp`, `Weapons/EGEEjectedProp.cpp` | Kapı kanadı ve kovanlar NavMesh'i etkilemez. |

## Düşman nasıl davranır

| Durum | Ne zaman | Ne yapar |
|---|---|---|
| `Idle` | Başlangıç | Yerinde bekler. |
| `Investigate` | Adım, kapı, kovan, mekanik ses duydu; fener üstüne düştü; yerde arkadaşını gördü; uzakta silah sesi | Kaynağa yürür (sessiz kaynaksa yavaş yürüyüşle), varınca 6 sn o yöne nişan alıp bekler, sonra yerine döner. |
| `Combat` | Oyuncuyu gördü, oyuncu tarafından vuruldu ya da arkadaşı bağırarak yerini bildirdi | Aşağıdaki çatışma kararları. |
| `Search` | Hedefi 7 sn göremedi | Son bilinen yere gider, çevresinde 25 sn dolaşır. |
| `Surrendered` | Moral denetimini geçemedi | Silahı bırakır, durur. `F` ile kelepçelenir. |
| `FakeSurrender` | Teslim olanların %25'i | Aynı görünür; 2.5–7 sn sonra silahını çekip ateş eder. O ana kadar kelepçelenirse gerçekten tutuklanır. |
| `Arrested`, `Down` | Kelepçelendi / bilinci kapandı ya da öldü | Etkisiz. |

Çatışmada her 0.5 saniyede bir karar:

- **Hedefi görüyor, açıkta:** baskılanıyorsa, şarjör değiştiriyorsa ya da %35 olasılıkla **sipere koşar** (hedeften görünmeyen, en yakın, tercihen kenarından ateş edilebilen nokta). Bir arkadaşı hedefle çatışıyorsa %12 olasılıkla **yandan dolanır**.
- **Hedefi görüyor, siperde ya da kararlı:** kısa serilerle ateş eder. Nişan hatası hareket, baskılanma ve acıyla büyür; ilk temasta 0.45 sn tepki süresi vardır.
- **Hedefi görmüyor, siperde:** siperin kenarını bulur. %40 olasılıkla **kenardan bakmaya çıkar**; çıkmazsa ve hedef 4 saniyeden kısa süre önce görüldüyse silahı kenardan uzatıp son bilinen yere **kör ateş** açar (4.5 kat nişan hatası).
- **Vurulunca:** siperini geçersiz sayar ve yeni siper arar.

Her kararı bağırarak duyurur (temas, ateş altındayım, şarjör, dolanıyorum, adam vuruldu, arıyorum, teslim). Bağırma bir gürültü olayıdır: oyuncu duyar, 25 m içindeki arkadaşlar hedefin yerini öğrenir.

Moral (her 2 sn): teslim olma olasılığı = acı × 0.18 + baskılanma × 0.12 + yerdeki arkadaş × 0.08 + silah boşsa 0.10 + 5 m içinden silah doğrultulmuşsa 0.15.

## Ses

| Olay | Davranış |
|---|---|
| Silah sesi | Dinleyiciye ses hızıyla ulaşır (100 m'de 0.29 sn). 40 m'den uzaksa boğuk, uzun kuyruklu kayıt. Gürültüsü 5'in üstündekiler tüfek, altındakiler tabanca. Kendi atışın gecikmesizdir. |
| Mermi çatlaması | Ses üstü mermi 2.5 m içinden geçerse en yakın noktada çalınır; silah sesinden **önce** duyulur. |
| İsabet | Yüzeye göre sert / metal / yumuşak; sekmede ek olarak vınlama. Düzey merminin enerjisine bağlıdır. |
| Adım | Ayağın altındaki yüzey türüne göre beton / metal / ahşap-çamur / enkaz / su. Düzey yürüyüşe ve duruşa bağlıdır. |
| Kapı | Gıcırtı, çarpma, kilit tıkırtısı, kırılma. |
| İç / dış mekân | Dinleyicinin 15 m üstüne kadar tavan varsa iç mekân yankısı (0.9 sn), yoksa dış mekân (2.8 sn). |
| Tıkanma | Duvar arkasındaki sesler süzülür (1400 Hz) ve kısılır. |
| Beden | Nabız 95'in üstündeyken kalp atışı; çınlama `GetTinnitus()` ile orantılı döngü. |
| Ortam | Telsiz cızırtısı (18–55 sn arayla); yağmur döngüsü (`SetRainIntensity`, Faz 7 haritası açar). |

## Doğrulananlar

| Denetim | Sonuç |
|---|---|
| C++ sözdizimi, taklit Unreal başlıklarına karşı (g++ ve clang++) | 28/28 `.cpp` geçti |
| Başlıkta bildirilip gövdesi yazılmamış üye işlev taraması | 286 bildirim, eksik yok |
| Ses adları: `ege_synth.py` listesi = `EGEAudioSettings.cpp` yolları = `EEGESound` üye sayısı | 29 = 29 = 29 |
| **Ses sentezi bu ortamda çalıştırıldı** (1.7 sn) | 29 WAV: 48 kHz, 16 bit, tek kanal; hepsi tepe 0.89; tek seferlik sesler sessizlikte bitiyor |
| Döngü dikişleri | Çınlama: dikişte sapma 1e-11. Yağmur: sarma adımı (0.48) olağan örnek adımı aralığında (ortalama 0.24, en büyük 1.20) |
| Tutarlılık denetimi, Python `py_compile`, PowerShell biçim denetimi | temiz, 5/5, 7/7 |

Seslerin **kulağa nasıl geldiği dinlenmedi**; yalnızca biçim, düzey ve süreklilik ölçüldü.

## Denetçinin bakması gerekenler

### Derleme

| # | Varsayım | Nerede |
|---|---|---|
| Q1 | `AAIController`: `OnPossess`, `OnUnPossess`, `MoveToLocation`, `GetMoveStatus`, `SetFocalPoint`, `ClearFocus(EAIFocusPriority::Gameplay)`, `StopMovement`, `SetPerceptionComponent` | `EGEEnemyController.cpp` |
| Q2 | Kurucuda `CreateDefaultSubobject<UAISenseConfig_Sight/Hearing/Damage>`; alan adları `SightRadius`, `LoseSightRadius`, `PeripheralVisionAngleDegrees`, `HearingRange`, `DetectionByAffiliation`; `ConfigureSense`, `SetDominantSense(GetSenseImplementation())` | aynı |
| Q3 | `OnTargetPerceptionUpdated.AddUniqueDynamic` imzası `(AActor*, FAIStimulus)`; `FAIStimulus::Type`, `Tag`, `StimulusLocation`, `WasSuccessfullySensed()`; `UAISense::GetSenseID<UAISense_Sight>()` | aynı |
| Q4 | `UNavigationSystemV1::GetCurrent(const UWorld*)`, `ProjectPointToNavigation(Point, FNavLocation&, Extent)`, `GetRandomReachablePointInRadius` `const` nesnede çağrılabiliyor | `EGETacticalQuery.cpp`, `EGEEnemyController.cpp` |
| Q5 | `TActorIterator<T>(const UWorld*)` (`EngineUtils.h`); `EPathFollowingStatus`, `EPathFollowingRequestResult` (`Navigation/PathFollowingComponent.h`) | `EGEEnemyController.cpp` |
| Q6 | `ACharacter`: `AIControllerClass`, `AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned`; üç tabandan türetme (`ACharacter`, iki arayüz) | `EGEEnemyCharacter.h/.cpp` |
| Q7 | `UMeshComponent::SetVectorParameterValueOnMaterials(FName, FVector)`; motorun temel şekil materyalinde `Color` parametresi | `EGEEnemyCharacter.cpp` |
| Q8 | `UTickableWorldSubsystem::OnWorldBeginPlay(UWorld&)`; `Deinitialize` içinde `GetWorld()` hâlâ geçerli | `EGEAudioSubsystem.cpp` |
| Q9 | `USoundAttenuation::Attenuation` alanları: `bAttenuate`, `bSpatialize`, `DistanceAlgorithm` (`EAttenuationDistanceModel::NaturalSound`), `AttenuationShape`, `AttenuationShapeExtents`, `FalloffDistance`, `bEnableOcclusion`, `OcclusionTraceChannel`, `OcclusionLowPassFilterFrequency`, `OcclusionVolumeAttenuation` | aynı |
| Q10 | `UGameplayStatics::PlaySoundAtLocation`, `PlaySound2D`, `SpawnSound2D(..., bPersist, bAutoDestroy)`, `ActivateReverbEffect(Object, UReverbEffect*, FName, Priority, Volume, FadeTime)`; `NewObject<UReverbEffect>` + `DecayTime` | aynı |
| Q11 | `TMap<EEGESound, ...>` ve `TSet<EEGESound>`: `enum class` anahtarının özeti | `EGEAudioSettings.h`, `EGEAudioSubsystem.h` |
| Q12 | `range-for` ile `{ 1.0, -1.0 }` başlatıcı listesi; `FVector::RotateAngleAxis` | `EGETacticalQuery.cpp` |
| Q13 | `UActorComponent::SetCanEverAffectNavigation(bool)` kurucuda | `EGEDoor.cpp`, `EGEEjectedProp.cpp` |

### Çalışma anı

`L_Dev_Sandbox`: iki düşman karanlık odada, biri binanın arkasında. NavMesh'i görmek için konsolda `show Navigation`.

| # | Sınama | Beklenen | Yanlışsa |
|---|---|---|---|
| R1 | `show Navigation` | Zemin yeşil; kapı aralığından geçiyor | Yeşil yoksa: `NavBounds` hacmi boş üretilmiş olabilir (S2) ya da `RuntimeGeneration` uygulanmamış |
| R2 | Odaya yavaş yürüyüşle (`Sol Alt`) yaklaş, kapıyı tekerlekle arala | Düşmanlar tepki vermez | `SlowGait.FootstepLoudness`, `HearingRange` |
| R3 | Odanın dışında koş | Bir düşman kapıya doğru gelir, bakar, döner | `HandlePerception` işitme dalı; hiç tepki yoksa Q3 |
| R4 | Kapıyı tekmele | Düşmanlar alarma geçer (bağırma sesi), kapıya nişan alır | `Noise.DoorBreach` etiketi |
| R5 | Kapıdan gir | Kısa bir gecikmeyle ateş açarlar; biri sipere koşar | `ReactionTime`, `CoverSeekChance`; hiç ateş yoksa `UpdateFire` |
| R6 | Geri çekil, köşeyi tut | Siperdeki düşman kenardan çıkar ya da kör ateş açar; 7 sn sonra seni aramaya gelir | `PeekChance`, `BlindFireWindow`, `SearchDelay` |
| R7 | Düşman ateşi altında dur | Mermi çatlaması, sonra silah sesi; görüş daralır; isabet alınca kamera sarsılır | Ses yoksa S1; daralma yoksa Faz 5 P7 |
| R8 | Birini bacağından vur, yanına git, silah doğrult | Bir süre sonra teslim olabilir (silahı kaybolur, durur); `F` ile kelepçelenir | Moral katsayıları; `TryArrest` |
| R9 | Karanlık odada feneri (`T`) düşmana tut | Düşman ışığın geldiği yöne döner ve gelir | `TickSenses` fener dalı |
| R10 | Bir düşmanı sessizce etkisiz bırak (uzaktan tek atış), diğerinin onu görmesini bekle | Diğeri bağırır ve cesede gelir | `BodyNoticeDistance` |
| R11 | Binanın arkasındaki düşmana uzaktan ateş ettir (kendini göster) | Silah sesi gecikmeli ve boğuk | `DistantGunshotDistance` |
| R12 | Odaya girip çık | Yankı iç / dış arasında değişir | `CeilingProbeHeight`; değişmiyorsa Q10 |
| R13 | `ege.Hurt 1 60` | Kalp atışı duyulur ve hızlanır | `HeartbeatAudibleRate` |
| R14 | Atış alanındaki sac levhaya ve betona ateş et | İsabet sesleri farklı | `GetImpactSound`; aynıysa Faz 4 L6 |

### Python (editör)

| # | Varsayım |
|---|---|
| S1 | `unreal.AssetImportTask` (`filename`, `destination_path`, `destination_name`, `automated`, `replace_existing`, `save`) ve `AssetToolsHelpers.get_asset_tools().import_asset_tasks` arayüzsüz oturumda WAV'ı SoundWave olarak içe aktarıyor; SoundWave'in `looping` özelliği |
| S2 | `EditorActorSubsystem.spawn_actor_from_class(unreal.NavMeshBoundsVolume, ...)` 200 cm'lik küp fırçalı bir hacim üretiyor ve ölçek sınırları büyütüyor |
| S3 | Editörün gömülü Python'u `ege_synth.py`'yi `Tools/Editor` klasöründen içe aktarabiliyor (`build_content.py` yolu `sys.path`'e ekler) |
| S4 | `unreal.load_class(None, "/Script/EGEBodycam.EGEEnemyCharacter")`; haritaya yerleştirilen düşman oyun başında denetleyicisini alıyor |

Düzeltmeler `Docs/Faz6-Denetim-Notlari.md` dosyasına yazılır.

## Bu fazda yapılmayanlar

- **Konuşma:** bildirimler anlaşılır söz değil, insan sesine benzeyen kısa bir bağırmadır. Oyuncuya "eller yukarı" dedirten bir komut tuşu yok.
- **Düşman animasyonu ve gövdesi:** silindir ve küp. Çömelme, siperde alçalma, eğilme görselleştirilmez (siper, görüş hattı kesilerek sağlanır).
- **Devriye rotaları:** düşmanlar yerleştirildikleri yerde bekler.
- **Genel sesin kısılması:** çınlama sırasında diğer sesler boğuklaşmaz; yalnızca çınlama eklenir.
- **Düşmanın el feneri, bomba, kapı arkasından ateş.**
