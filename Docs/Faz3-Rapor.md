# Faz 3 — Yapılanlar ve denetim listesi

- **Tarih:** 22 Aralık 2026
- **Kapsam:** Ağırlıklı hareket, duruşlar, dayanıklılık, kademeli eğilme, etkileşim, fiziksel kapı, gürültü olayları.
- **Durum:** Unreal Engine ile derlenmedi, editörde çalıştırılmadı, Python betikleri çalıştırılmadı.

## Eklenen ve değişen dosyalar

| Dosya | İçerik |
|---|---|
| `Source/EGEBodycam/Core/EGENoiseSubsystem.h/.cpp` | `UWorldSubsystem`. Oyundaki her gürültü (`EEGENoiseType`: adım, kapı gıcırtısı/çarpması/zorlaması/kırılması, silah, kovan, ses...) tek yerden bildirilir: `UAISense_Hearing`'e ve `OnNoise` temsilcisine. |
| `Movement/EGECharacterMovementComponent.h/.cpp` | `UCharacterMovementComponent` alt sınıfı: üç yürüyüş (yavaş, taktik, sprint), üç duruş (ayakta, çömelmiş, yüzüstü), dayanıklılık, mesafeye bağlı adım olayları. |
| `Movement/EGELeanComponent.h/.cpp` | Tuş basılı tutuldukça artan eğilme; duvar denetimi; çıktıyı gövde kamerasına duruş kayması olarak verir. |
| `Interaction/EGEInteractable.h` | Yerel arayüz: `Interact`, `AdjustInteraction`, `ForceInteract`. |
| `Interaction/EGEInteractionComponent.h/.cpp` | Kameradan `Interaction` kanalında tarama, arada engel denetimi, tekme bekleme süresi ve bedeli. |
| `Interaction/EGEDoor.h/.cpp` | Menteşesi etrafında ataletle dönen kapı: itme, tekerlekle aralama, tekmeyle kırma, kilit, sınırda sekme, kasada kapanma, yolundaki piyonda durma, gürültü bildirimi, kırılma şoku. |
| `Camera/EGEBodycamComponent.h/.cpp` | `SetPoseOffset` eklendi; kamera kayması = duruş (eğilme) × sarsıntı. |
| `Input/EGEInputSettings.h` | Dokuz yeni tuş ayarı. |
| `Input/EGEInputSubsystem.h/.cpp` | Dokuz yeni Input Action; `GetAction(FName)` ve `EGEInputActions` adları. |
| `Character/EGECharacter.h/.cpp` | Hareket bileşeni sınıfı değiştirildi; eğilme ve etkileşim bileşenleri; yeni girdi bağlamaları; duruşa göre kamera ve mesh yüksekliği. |
| `Tools/Editor/build_dev_map.py` | Ekleyici hale geldi: harita varsa açar, eksik aktörleri etiketine göre ekler. İki kapı ve alçak tavanlı bir geçit eklendi. |
| `Tools/Bootstrap.ps1` | Üretici betikler değişince içerik adımını yeniden çalıştırır (`Saved\EGE\content.stamp`). |

## Tuşlar

| Eylem | Varsayılan | Davranış |
|---|---|---|
| Sprint | `Sol Shift` | Basılı tutulur. Yalnızca ayakta ve ileri doğru (±50°). Dayanıklılık harcar. |
| Yavaş yürüyüş | `Sol Alt` | Basılı tutulur. Adım sesi en düşük. |
| Çömelme | `Sol Ctrl` | Aç/kapat. |
| Yüzüstü yatma | `Z` | Aç/kapat. |
| Eğilme | `Q` / `E` | Basılı tutuldukça artar; bırakınca merkeze döner. |
| Etkileşim | `F` | Kapıda: kanadı kendinden uzağa iter. |
| İnce ayar | Fare tekerleği | Kapıya bakarken: ileri = arala, geri = kapat. |
| Tekme | `Space` | Kapıda: kilidi zorlar, kırar. |

Hepsi **Project Settings → Game → EGE Input** altından değiştirilir.

## Tasarım kararları

1. **Hareket Unreal'ın `Crouch` düzeneğini kullanmıyor.** Üç duruş tek yoldan yönetilir: kapsülün yarı yüksekliği hedefe sabit hızla yaklaşır, kapsül aynı miktarda aşağı/yukarı taşınır, yükselmeden önce yer denetlenir. Yüzüstü duruş kapsülü yarıçapına kadar küçültür (küre); gerçek bir yatay kapsül değildir.
2. **Ağırlık hissi üç şeyden gelir:** düşük ivme (yürüyüşe göre 300–700 cm/sn²), zayıf fren sürtünmesi (durunca süzülme) ve Faz 2'deki adım darbeleri. Hız değerleri: yavaş 90, taktik 220, sprint 480 cm/sn.
3. **Adım olayı animasyondan değil mesafeden üretilir** (`StepDistance`). Mesh ve animasyon olmadan da yapay zekâ adımları duyar. Kamera sarsıntısındaki adım fazı ayrıdır (Faz 2) ve aynı hıza bağlı olduğu için yakın düşer; birebir eşlenmesi Faz 6'da ses eklenirken yapılacak.
4. **Dayanıklılık yalnızca sprintte ve tekmede harcanır.** Biterse sprint kilitlenir, `ExhaustionRecoverThreshold` değerine dolana kadar açılmaz. `GetExertion()` kamera nefesini besler.
5. **Eğilme gövdeyi değil kamerayı kaydırır** (yana 30 cm, 14° yatma). Kapsül yerinde kalır; düşman bu fazda oyuncunun kapsülünü görür. Faz 4'te silah, Faz 6'da görünürlük hesabı eğilmeyi dikkate alacak.
6. **Kapı fizik motoruyla değil, kendi açısal modeliyle döner.** Kinematik ve belirlenimci: açı, açısal hız, üstel sönüm. Chaos menteşe kısıtı dar koridorda titreme ve sıkışma üretir; yapay zekânın kapıyı öngörmesi de zorlaşır.
7. **İtme her zaman itenden uzağadır** ve kanadın o anki düzlemine göre hesaplanır. Kapı iki yöne açılır. Senden uzağa açılmış kapıyı kapatmak için tekerlek kullanılır.
8. **Tekerlekle aralama gıcırtı eşiğinin altındadır** (22°/sn < 35°/sn): sessizdir. Hızlı itiş ve çarpma ses çıkarır; ses şiddeti hızla orantılıdır.
9. **Gürültüler tek alt sistemden geçer.** Faz 6'da yapay zekâ `UAISense_Hearing` etiketlerini (`Noise.Footstep`, `Noise.DoorBreach`...), ses sistemi `OnNoise` temsilcisini dinleyecek. Bu fazda ses çalınmaz.
10. **Geliştirme haritası betiği ekleyicidir.** Var olan aktörlere dokunmaz; her faz yeni aktör ekleyebilir.

## Doğrulananlar

| Denetim | Sonuç |
|---|---|
| C++ sözdizimi, taklit Unreal başlıklarına karşı (g++ ve clang++) | 15/15 `.cpp` geçti |
| Başlıkta bildirilip gövdesi yazılmamış üye işlev taraması | 109 bildirim, eksik yok (tarama, bilerek eklenen eksik bir bildirimi yakaladı) |
| Tutarlılık denetimi (ini ↔ C++ tabloları, modül adları, include yolları, makro üst verisi ASCII) | temiz |
| Python betikleri `py_compile` | 3/3 |
| PowerShell betikleri biçim denetimi (BOM, CRLF, parantez/tırnak dengesi) | 7/7 |

Taklit başlıklar motorun yerini tutmaz: aşağıdaki listedeki her madde gerçek derlemede yanlış çıkabilir.

## Denetçinin bakması gerekenler

### Derleme

| # | Varsayım | Nerede |
|---|---|---|
| I1 | `ObjectInitializer.SetDefaultSubobjectClass<T>(ACharacter::CharacterMovementComponentName)` ile hareket bileşeni sınıfı değişiyor; yalnızca `FObjectInitializer` alan kurucu yeterli | `EGECharacter.cpp` |
| I2 | `UCharacterMovementComponent`: `GetMaxSpeed`, `GetMaxAcceleration`, `GetMaxBrakingDeceleration` sanal ve `const`; `bForceNextFloorCheck`, `bUseSeparateBrakingFriction`, `BrakingFriction`, `GroundFriction` erişilebilir; `CharacterOwner`, `UpdatedComponent` alt sınıftan kullanılabiliyor | `EGECharacterMovementComponent.cpp` |
| I3 | `USceneComponent::GetCollisionObjectType()` ve `MoveComponent(Delta, Quat, bSweep, Hit, MOVECOMP_NoFlags, ETeleportType::TeleportPhysics)` | aynı |
| I4 | `FCollisionQueryParams(SCENE_QUERY_STAT(Ad), false, Aktör)`; `Aktör` olarak `TObjectPtr<ACharacter>` ve `const AActor*` kabul ediliyor | hareket, eğilme, etkileşim, kapı |
| I5 | `UWorld`: `OverlapBlockingTestByChannel`, `OverlapAnyTestByObjectType`, `SweepSingleByChannel`, `LineTraceSingleByChannel` imzaları; `FCollisionShape::MakeCapsule/MakeSphere/MakeBox`; `FCollisionObjectQueryParams(ECC_Pawn)` | aynı dosyalar |
| I6 | `UINTERFACE(MinimalAPI)` + UFUNCTION'sız saf sanal işlevli `IEGEInteractable`; `Cast<IEGEInteractable>(AActor*)` | `EGEInteractable.h`, `EGEInteractionComponent.cpp` |
| I7 | `UAISense_Hearing::ReportNoiseEvent(UObject*, FVector, float, AActor*, float, FName)`; `GEngine->GetWorldFromContextObject(..., EGetWorldErrorMode::ReturnNull)`; `AIModule` özel bağımlılık olarak yeterli | `EGENoiseSubsystem.cpp` |
| I8 | `UENUM` + `USTRUCT` + `UCLASS` aynı başlıkta; `DECLARE_MULTICAST_DELEGATE_OneParam/TwoParams`; `Broadcast` `const` olmayan işaretçiden çağrılıyor | `EGENoiseSubsystem.h`, `EGECharacterMovementComponent.h` |
| I9 | `ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Engine/BasicShapes/Cube.Cube"))`; `UCollisionProfile::BlockAllDynamic_ProfileName`; kurucuda `SetCollisionResponseToChannel` | `EGEDoor.cpp` |
| I10 | `FConstPlayerControllerIterator` ile `It->Get()` | aynı |
| I11 | `TMap<FName, TObjectPtr<UInputAction>>` `UPROPERTY(Transient)` olarak; ad alanı içinde `EGEBODYCAM_API extern const FName` | `EGEInputSubsystem.h/.cpp` |
| I12 | `EKeys::LeftShift`, `LeftAlt`, `LeftControl`, `Z`, `Q`, `E`, `F`, `SpaceBar`, `MouseWheelAxis` | `EGEInputSettings.h` |
| I13 | `FTransform * FTransform` sırası: `Sarsıntı * Duruş` = önce sarsıntı, sonra duruş | `EGEBodycamComponent.cpp` |

### Çalışma anı

Bootstrap'ten sonra `L_Dev_Sandbox` haritasında **Play** ile sına. Beklenen sonuç çıkmazsa "yanlışsa" sütunundaki değere bak.

| # | Sınama | Beklenen | Yanlışsa |
|---|---|---|---|
| J1 | `W` ile yürü, bırak | Hızlanma ve durma belirgin biçimde gecikir; anında durmaz | `TacticalGait`, `BrakingFriction`, `GroundFriction` |
| J2 | `Sol Shift` + `W` | Hız artar; yana ya da geriye giderken artmaz | `SprintMaxAngleFromForward` |
| J3 | Sprinti 9 saniye sürdür | Sprint kesilir; nefes sarsıntısı büyür; bir süre yeniden başlamaz | `SprintDrainPerSecond`, `ExhaustionRecoverThreshold` |
| J4 | `Sol Ctrl` | Kamera yumuşakça alçalır; hız düşer; tekrar basınca yükselir | Kamera yerinde kalıyorsa: `UpdateStanceVisuals`; karakter zemine gömülüyor ya da havada kalıyorsa: `UpdateStance` içindeki `MoveComponent` |
| J5 | `Z` | Kamera yere yakın (26 cm); çok yavaş sürünme | `ProneHalfHeight`, `ProneCameraHeight` |
| J6 | Alçak geçide (`Crawl_Ceiling`, 130 cm) ayakta girmeyi dene; sonra çömelip gir ve içeride `Sol Ctrl` ile ayağa kalkmayı dene | Ayakta girilmez; çömelince girilir; içeride duruş değişmez | `HasRoomForHalfHeight`, `CrouchedCapsuleHalfHeight` |
| J7 | `E` tuşunu kısa ve uzun bas | Kısa basış az, uzun basış tam eğilme; bırakınca döner; kamera yatar | `LeanRate`, `MaxLateralCm`, `MaxRollDegrees` |
| J8 | Sağında duvar varken `E` | Kamera duvarın içine girmez | `WallProbeRadius`; tarama kanalı `ECC_Camera` |
| J9 | Oda kapısına (`Room_Door`) bak, `F` | Kapı senden uzağa döner, yavaşlayarak durur | Hiç tepki yoksa: `Interaction` kanalı yanıtı (I9), `ReachDistance` |
| J10 | Kapıya bak, tekerleği ileri çevir | Her çentikte yaklaşık 2.5° aralanır; geri çevirince kapanır | `WheelStepDegrees`; tekerlek değeri gelmiyorsa `IA_Adjust` eşlemesi |
| J11 | Açık kapıyı hızla it, sınıra çarpsın | Geri seker | `LimitRestitution` |
| J12 | Kapının dönüş yolunda dur, kapıyı kendine doğru çek (tekerlek geri) | Kapı sana dayanıp durur, içinden geçmez | `IsBlockedAtAngle` |
| J13 | Avludaki kilitli kapıya (`Yard_LockedDoor`) `F` | Açılmaz | `bLocked` özelliği haritada ayarlanmamış olabilir (K3) |
| J14 | Aynı kapıya `Space` iki kez | İlk tekmede açılmaz, ikincide savrulur; kamera sarsılır; iki tekme arasında bekleme var | `KickLockDamage`, `KickCooldown`, `BreachShockStrength` |
| J15 | Konsolda `log LogAIPerception Verbose` açıkken yürü | Gürültü olayları üretiliyor (Faz 6'da dinleyici eklenecek) | `UEGENoiseSubsystem::Report` |

### Python (editör)

| # | Varsayım |
|---|---|
| K1 | `LevelEditorSubsystem.load_level(yol)` arayüzsüz oturumda haritayı açıyor; `EditorActorSubsystem.get_all_level_actors()` ve `get_actor_label()` çalışıyor |
| K2 | `unreal.load_class(None, "/Script/EGEBodycam.EGEDoor")` derlenmiş yerel sınıfı döndürüyor ve `spawn_actor_from_class` onu yerleştiriyor |
| K3 | Yerel `UPROPERTY` adları Python'da `door_width`, `door_height`, `locked` (`bLocked` → `locked`); `set_editor_property` sonrası `OnConstruction` yeniden çalışıp kanat boyutunu güncelliyor |
| K4 | `Bootstrap.ps1`: `Get-FileHash` ile betik özeti, `Saved\EGE\content.stamp`; başarı satırı `SONUC: tum adimlar tamam` log'da bulunuyor |

Düzeltmeler `Docs/Faz3-Denetim-Notlari.md` dosyasına yazılır.

## Bu fazda yapılmayanlar

- **Ses:** gürültü olayları üretiliyor ama hiçbir ses çalınmıyor (Faz 6).
- **Kapı mesh'i ve kolu:** kapı ölçeklenmiş bir küp. `Panel` bileşenine editörde başka bir mesh atanabilir.
- **Kapının parçalanması:** kırılan kapı savrulur, menteşeden kopmaz.
- **Yüzüstü duruşta gövde yönü:** kapsül küre olduğu için dar yerlerden gerçekte sığmayacağı biçimde dönebilir.
- **Eğilirken gövdenin görünürlüğü:** yalnızca kamera kayar (karar 5).
