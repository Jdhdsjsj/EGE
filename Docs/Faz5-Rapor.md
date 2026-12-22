# Faz 5 — Yapılanlar ve denetim listesi

- **Tarih:** 22 Aralık 2026
- **Kapsam:** Bölgesel hasar, yelek, kanama, tedavi (bandaj, turnike), acı, baskılanma, kulak çınlaması, görüş daralması.
- **Durum:** Unreal Engine ile derlenmedi, editörde çalıştırılmadı.

## Eklenen ve değişen dosyalar

| Dosya | İçerik |
|---|---|
| `Source/EGEBodycam/Health/EGEHealthTypes.h` | Bölge, yaşam durumu ve tedavi enum'ları; `FEGERegionSettings`, yara ve hasar kayıtları. |
| `Health/EGEHealthComponent.h/.cpp` | Yedi bölgede sağlık, yelek, kanayan yaralar, kan hacmi, tedavi, acı / baskılanma / çınlama, nabız; kamera, hareket ve silah üzerindeki etkiler. `ege.Hurt` sınama komutu. |
| `Camera/EGEBodycamComponent.h/.cpp` | `SetImpairment(Tunnel, Desaturation)`: lens vinyetini büyütür, renkleri soldurur. |
| `Movement/EGECharacterMovementComponent.h/.cpp` | `SetInjurySpeedScale`, `SetSprintBlocked`. |
| `Weapons/EGEWeaponComponent.h/.cpp` | `SetSwayMultiplier`, `SetHandsBusy`. |
| `Character/EGECharacter.h/.cpp` | `IEGEBulletTarget` uygular; sağlık bileşeni; tedavi tuşları; bilinç kapanınca yere yığılma. |
| `Input/EGEInputSettings.h`, `EGEInputSubsystem.h/.cpp` | Bandaj (`H`) ve turnike (`G`). |

## Model

Mermi bir karaktere çarptığında balistik alt sistemi `ReceiveBulletHit` çağırır; karakter bunu sağlık bileşenine iletir:

1. **Bölge.** İskelet mesh'ine isabette kemik adından (`BoneRegions`), kapsüle isabette isabet noktasının kapsül yüksekliğine oranından bulunur: %86 üstü baş, %62 üstü göğüs, %48 üstü karın, altı bacaklar; gövde hizasında yana uzak isabetler kol.
2. **Yelek** (göğüs ve karın). Kestiği enerji = (giriş kaybı + kalınlık × cm başına kayıp) × dayanıklılık ÷ delme çarpanı; değerler balistik yüzey tablosundaki `BodyArmor` satırından gelir. Soğurduğu enerji kadar yıpranır, altındaki bölgeye künt hasar bırakır.
3. **Doku.** Kalan enerjiden bölge kalınlığının izin verdiği kadarını soğurur; fazlası mermiyle birlikte arkadan çıkar. Hasar = soğurulan enerji × `DamagePerJoule`.
4. **Yara.** Delici her isabet kanayan bir yara açar; %15 olasılıkla atardamardır (3.5 kat hızlı).

Aynı formüller Python'da çalıştırıldı (varsayılan değerlerle):

| Fişek | Hedef | Sıfıra kadar isabet | Hasarlar |
|---|---|---|---|
| 5.56 | Plaka yelek (4 cm), göğüs | 3 | 20, 35, 54 (yelek yıprandıkça artar) |
| 5.56 | Yumuşak yelek (2 cm), göğüs | 2 | 58, 70 |
| 5.56 | Yeleksiz göğüs | 2 | 90, 90 |
| 5.56 / 9 mm | Baş | 1 | 65 / 62 |
| 9 mm | Yelek, göğüs | 17 | 6'şar (künt travma; mermi yelekte kalır) |
| 9 mm | Yeleksiz göğüs | 2 | 62, 62 |

Yeleksiz göğüs yarası (5.56) tedavi edilmezse: 19. saniyede etkiler başlar, 62. saniyede bilinç kapanır, 80. saniyede ölüm.

## Tasarım kararları

1. **Can barı, sayı ve kendiliğinden iyileşme yok.** Bandaj ve turnike kanamayı durdurur; kaybedilen kan ve bölge sağlığı geri gelmez.
2. **Durum görüntüyle anlatılır.** Kan kaybı, acı ve baskılanma lens vinyetini büyütür (görüş daralır) ve renkleri soldurur; her nabız vuruşunda görüş bir an daha kararır, nabız stresle 72'den 165'e çıkar. Bacak yarası hızı düşürür ve koşmayı engeller; kol yarası, acı ve baskılanma silah salınımını büyütür.
3. **Yaşam durumları:** sağlam → yaralı → bilinç kapalı → ölü. Baş ya da göğüs sıfıra inerse ya da kan %35'in altına düşerse ölüm; karın sıfıra inerse ya da kan %50'nin altına düşerse bilinç kapanır. Uzuv kaybı öldürmez.
4. **Oyuncu yere yığılınca kamera kayda devam eder.** Girdi kesilir, gövde yüzüstü duruşa geçer ve yana yatar; görüntü tamamen kararmaz. Görevin başarısız sayılması Faz 7'deki görev akışının işidir.
5. **Bandaj tek yarayı (4.5 sn), turnike bir uzvun tamamını (2.5 sn) durdurur.** Turnike hızlıdır ama uzvun işlevini %60'a indirir. İkisi de her zaman en çok kanayanı seçer; hedef seçme arayüzü yok. Tedavi sırasında silah iner, yürüyüş yavaşlar.
6. **Baskılanma, merminin gerçekten yakından geçmesine bağlı.** Balistik alt sisteminin yakın geçiş olayı kullanılır (2.5 m içinde); ses altı mermiler yarı etkilidir.
7. **Kulak çınlaması** üç kaynaktan gelir: baş isabeti, 60 cm'den yakın geçen ses üstü mermi, 2.5 m'den yakında patlayan başkasının silahı. Bu fazda yalnızca değer tutulur (`GetTinnitus`); sesi Faz 6'da bağlanır.
8. **Yapay zekâ için hazır.** Bileşen kamera, hareket ve silah bileşenlerini bulursa sürer, bulamazsa atlar; aynı bileşen düşmanlarda da kullanılacak. Her hasar `UAISense_Damage` ile bildirilir.

## Doğrulananlar

| Denetim | Sonuç |
|---|---|
| C++ sözdizimi, taklit Unreal başlıklarına karşı (g++ ve clang++) | 22/22 `.cpp` geçti |
| Başlıkta bildirilip gövdesi yazılmamış üye işlev taraması | 209 bildirim, eksik yok |
| Tutarlılık denetimi, Python `py_compile`, PowerShell biçim denetimi | temiz, 3/3, 7/7 |
| Hasar modeli (aynı formüller Python'da) | Yukarıdaki tablo |

## Denetçinin bakması gerekenler

### Derleme

| # | Varsayım | Nerede |
|---|---|---|
| O1 | `UPROPERTY TMap<EEGEBodyRegion, FEGERegionSettings>` ve `TMap<FName, EEGEBodyRegion>`; kurucuda `Add` | `EGEHealthComponent.h/.cpp` |
| O2 | UPROPERTY olmayan sınıf üyesi C dizileri (`float RegionHealth[7] = {}`), `inline constexpr int32` ve `static_assert` UHT'den geçiyor | `EGEHealthTypes.h`, `EGEHealthComponent.h` |
| O3 | `UAISense_Damage::ReportDamageEvent(UObject*, AActor*, AActor*, float, FVector, FVector)` | `EGEHealthComponent.cpp` |
| O4 | Yerel çok yayınlı temsilcilerde `AddUObject(this, &Sınıf::İşlev)` ve `RemoveAll(this)` | aynı |
| O5 | `FAutoConsoleCommandWithWorldAndArgs` + `FConsoleCommandWithWorldAndArgsDelegate::CreateStatic`; `FCString::Atoi/Atof` | aynı |
| O6 | `FPostProcessSettings::bOverride_ColorSaturation`, `ColorSaturation` (`FVector4`) | `EGEBodycamComponent.cpp` |
| O7 | `AEGECharacter : public ACharacter, public IEGEBulletTarget`; `Cast<IEGEBulletTarget>(AActor*)` | `EGECharacter.h`, `EGEProjectileSubsystem.cpp` |
| O8 | `AActor::DisableInput(APlayerController*)` | `EGECharacter.cpp` |
| O9 | `TObjectPtr<AActor> == const AActor*` karşılaştırması | `EGEHealthComponent.cpp` (`HandleNoise`) |

### Çalışma anı

Konsol (`~`) komutu: `ege.Hurt <bölge> <hasar>`. Bölgeler: 0 baş, 1 göğüs, 2 karın, 3 sol kol, 4 sağ kol, 5 sol bacak, 6 sağ bacak.

| # | Sınama | Beklenen | Yanlışsa |
|---|---|---|---|
| P1 | `ege.Hurt 5 50` | Kamera sarsılır; yürüyüş yavaşlar; `Sol Shift` koşturmaz | `MinLegSpeedScale`, `SprintMinLegFunction` |
| P2 | Bekle (kanama sürüyor) | Bir süre sonra kenarlar kararır, renkler solar, nabızla birlikte görüş atar | `ImpairedBlood`, `BloodLossTunnel`, `PulseTunnel`; hiç değişmiyorsa `SetImpairment` (O6) |
| P3 | `G` | 2.5 sn silah iner; sonra kanama durur (görüş daha fazla kötüleşmez) | `TourniquetTime`, `StartTreatment` |
| P4 | `ege.Hurt 1 40`, sonra `H` | 4.5 sn silah iner; kanama durur | `BandageTime` |
| P5 | `ege.Hurt 4 60` | Silah belirgin biçimde titrer | `ArmInjurySway` |
| P6 | `ege.Hurt 1 200` | Oyuncu yere yığılır: kamera zemine iner ve yana yatar, girdi kesilir, saat ve REC çalışmayı sürdürür | `HandleVitalStateChanged` |
| P7 | Atış alanındaki beton levhaya çok dar açıyla ateş edip sekenlerin yakından geçmesini sağla ya da Faz 6'dan sonra düşman ateşi altında kal | Görüş kısa süre daralır, silah titrer | `SuppressionPerFlyby`; olay gelmiyorsa `RegisterFlybyListener` |
| P8 | Faz 6'dan sonra: düşmana göğüsten ve baştan ateş et | Baş tek isabet; yeleksiz göğüs iki isabet | Bölge sınırları (`HeadMinHeight` ...) |

Düzeltmeler `Docs/Faz5-Denetim-Notlari.md` dosyasına yazılır.

## Bu fazda yapılmayanlar

- **Ses:** kalp atışı, çınlama, inleme (Faz 6).
- **Düşme hasarı ve patlama:** `ApplyDamage` hazır, çağıran yok.
- **Kan izi, yara dokusu, ragdoll:** asset gerektirir. Yığılan karakter kapsül olarak kalır.
- **Başkasını tedavi etme ve taşıma.**
