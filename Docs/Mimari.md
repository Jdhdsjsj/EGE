# Mimari

## Klasör yapısı

```
EGE/
├─ EGEBodycam.uproject
├─ README.md   .gitignore   .gitattributes   .editorconfig
│
├─ Config/
│  ├─ DefaultEngine.ini      Render (Lumen, Nanite, VSM, TSR), DX12/SM6, fizik yüzeyleri, trace kanalları, ses
│  ├─ DefaultGame.ini        Proje kimliği, paketleme
│  └─ DefaultInput.ini       Enhanced Input sınıfları
│
├─ Shaders/
│  └─ EGEBodycamLens.ush            [Faz 2] Lens modeli (HLSL); materyaldeki Custom düğümü içerir
│
├─ Source/
│  ├─ EGEBodycam.Target.cs           Oyun hedefi (paketlenen .exe)
│  ├─ EGEBodycamEditor.Target.cs     Editör hedefi
│  └─ EGEBodycam/                    Tek runtime modül
│     ├─ EGEBodycam.Build.cs
│     ├─ EGEBodycam.h / .cpp         Modül tanımı, LogEGE
│     ├─ Core/                       [Faz 1] GameMode, GameInstance, PlayerController,
│     │                                       trace kanalı + yüzey sabitleri, yapılandırma denetimi
│     │                              [Faz 3] Gürültü alt sistemi (yapay zekâ işitmesi + ses için tek kaynak)
│     │                              [Faz 4] Motorla gelen yer tutucu mesh yolları
│     ├─ Input/                      [Faz 1] Girdi ayarları, C++ ile üretilen Input Action + Mapping Context
│     ├─ Character/                  [Faz 1 → 3] Oyuncu karakteri
│     ├─ Camera/                     [Faz 2] Bodycam bileşeni, prosedürel sarsıntı, pozlama sürücüsü
│     ├─ UI/                         [Faz 2] Diegetik REC arayüzü
│     ├─ Movement/                   [Faz 3] Ağırlıklı hareket, duruşlar, dayanıklılık, eğilme
│     ├─ Interaction/                [Faz 3] Etkileşim arayüzü ve bileşeni, fiziksel kapı
│     ├─ Weapons/                    [Faz 4] Silah bileşeni (serbest nişan, kinematik, şarjör, fener, lazer),
│     │                                       silah verisi (Data Asset), kovan
│     ├─ Ballistics/                 [Faz 4] Mermi alt sistemi, yüzey tablosu, delme, sekme, hedef arayüzü
│     ├─ Environment/                [Faz 4] Yüzey türü taşıyan yapı bloğu (gri kutu haritalar)
│     │                              [Faz 7] Vurulabilir lamba, kırılabilir cam, ortam aktörü
│     ├─ Health/                     [Faz 5] Sağlık bileşeni: bölgesel hasar, yelek, kanama, tedavi, baskılanma
│     ├─ AI/                         [Faz 6] Düşman karakteri ve silahı, denetleyici (algı + durum makinesi),
│     │                                       siper / kenar / kuşatma sorguları
│     ├─ Audio/                      [Faz 6] Ses alt sistemi (olay → ses, yayılma gecikmesi, iç/dış mekân), ses ayarları
│     └─ Mission/                    [Faz 7] Görev akışı (alt sistem), bölgeler, rehine, elektrik panosu
│
├─ Content/
│  ├─ EGE/                           Projeye ait asset'ler → Git LFS
│  │  ├─ Maps/Dev/                   Geliştirme haritaları (L_Dev_Sandbox)
│  │  ├─ Maps/Depot/                 Liman deposu: L_Depot (oyunun açılış haritası)
│  │  ├─ Core/                       Blueprint alt sınıfları (BP_EGECharacter ...)
│  │  ├─ Camera/                     Lens post-process materyali, kamera verileri
│  │  ├─ Characters/   Weapons/   AI/   Audio/   UI/   FX/
│  │  ├─ Materials/                  Ortak materyaller, fiziksel materyaller (PM_*)
│  │  ├─ Environment/                Haritaya özel montajlar (kapı, pano, kırılabilir cam)
│  │  └─ Data/                       DataAsset'ler (silah, mermi, yüzey tabloları)
│  └─ (diğer her klasör)             Harici içerik → .gitignore
│
├─ Docs/                             Kurulum, mimari, asset listesi, faz raporları, Yerel-Rapor.md (Bootstrap üretir)
├─ Tools/
│  ├─ Common.ps1                     Betiklerin ortak yardımcıları
│  ├─ Bootstrap.ps1                  Ön koşul kurulumu + derleme + harita üretimi + doğrulama + yerel rapor
│  ├─ Check-Prereqs.ps1              Salt okunur ortam denetimi
│  ├─ InitRepo.ps1                   Zip'ten kurulan klasörü depoya bağlar
│  ├─ BuildAndPackage.ps1            Win64 Shipping paketi, kurulum .exe'si, portable .zip
│  ├─ Installer.iss                  Inno Setup betiği
│  ├─ PublishRelease.ps1             GitHub Releases yayını
│  ├─ Check-ExternalAssets.ps1       Harici içerik denetimi (+ ExternalAssets.manifest.json)
│  └─ Editor/                        Editörde arayüzsüz çalışan, ekleyici Python betikleri (materyal, ses ve harita üretimi);
│                                     ege_synth.py sesleri saf Python ile sentezler; depot_plan.py görev haritasını tarif eder
└─ AGENTS.md                         Yerel yapay zekâ ajanı için çalışma kuralları
```

`Source/` altındaki klasörler ilgili faz başladığında oluşur; boş sınıf önceden açılmaz. `Content/EGE/` altındaki klasörler ise repoda hazır gelir (içlerinde yalnızca `.gitkeep` vardır), editörde elle oluşturmak gerekmez.

## Modül yapısı

| Modül | Tür | İçerik |
|---|---|---|
| `EGEBodycam` | Runtime | Oyunun tamamı |
| `EGEBodycamEditor` | Editor | Faz 6-7'de, ilk editöre özel araç gerektiğinde eklenecek (EQS test aracı, harita doğrulayıcı) |

**Neden tek runtime modül?** Karakter silahı, silah hasar sistemini, hasar sistemi yapay zekâyı, yapay zekâ karakteri tanımak zorunda. Bunları ayrı modüllere bölmek bu ölçekte derleme süresi kazandırmaz, yalnızca döngüsel bağımlılık ve arayüz kalabalığı üretir. Sınırlar klasörlerle çizilir; bir klasör gerçekten bağımsızlaşırsa (ör. balistik) sonradan modüle çıkarmak birkaç dosya taşımaktan ibarettir.

Klasörler arası bağımlılık yönü: `Core` ve `Input` kimseye bağlı değildir → `Character`, `Camera`, `Movement` bunlara bağlanır → `Weapons`, `Health` onların üstüne kurulur → `AI` ve `Mission` hepsini kullanır. Ters yönde include gerekiyorsa çözüm arayüzdür (`UINTERFACE`), doğrudan include değil.

## Kod kuralları

- **Sihirli sayı yok.** Ayarlanabilir her değer ya `UPROPERTY(EditAnywhere, BlueprintReadWrite)` ya `UDataAsset` ya da `UDeveloperSettings` (Project Settings'te görünür) üzerinden açılır. Kodda görünen sayılar yalnızca bu alanların varsayılan değerleridir.
- **Yarım kod yok.** `// TODO`, boş gövdeli fonksiyon, "burayı sen doldur" yorumu commit edilmez.
- **Önek:** tüm sınıflar `EGE` ile başlar (`AEGECharacter`, `UEGEInputSettings`).
- **Include:** modül köküne göre yazılır: `#include "Core/EGECollision.h"`.
- **Log:** tek kategori `LogEGE`; mesajın başında köşeli parantezle alt sistem: `[Input]`, `[Validation]`.
- **Metin:** C++ içindeki `TEXT("...")` ve `UPROPERTY` kategori adları ASCII'dir; Türkçe yalnızca yorumlarda kullanılır.

## Asset adlandırma

| Tür | Önek | Örnek |
|---|---|---|
| Harita | `L_` | `L_Dev_Sandbox`, `L_Depot` |
| Blueprint | `BP_` | `BP_EGECharacter` |
| Widget Blueprint | `WBP_` | `WBP_BodycamOverlay` |
| Materyal / örneği / fonksiyonu | `M_` / `MI_` / `MF_` | `M_BodycamLens` |
| Fiziksel materyal | `PM_` | `PM_Concrete` |
| Doku | `T_` | `T_LensDirt_D` |
| Statik / iskelet mesh | `SM_` / `SK_` | `SM_BreakerPanel` |
| Animasyon Blueprint | `ABP_` | `ABP_Operator` |
| Niagara sistemi | `NS_` | `NS_Impact_Concrete` |
| MetaSound kaynağı | `MSS_` | `MSS_Rifle_Fire` |
| Ses zayıflatma | `ATT_` | `ATT_Gunshot_Interior` |
| Behavior Tree / Blackboard / EQS | `BT_` / `BB_` / `EQS_` | `BT_Suspect` |
| DataAsset | `DA_` | `DA_Weapon_Rifle` |

Input Action (`IA_`) ve Mapping Context (`IMC_`) asset'i **oluşturulmaz**; bunlar `Input/EGEInputSubsystem.cpp` içinde kodla üretilir.

## Trace kanalları ve fiziksel yüzeyler

`Config/DefaultEngine.ini` ile `Source/EGEBodycam/Core/EGECollision.h` birebir eşleşmek zorundadır. Eşleşme her oyun açılışında denetlenir ve Output Log'a `[Validation]` satırları olarak yazılır.

| Kanal | Sabit | Varsayılan tepki | Kullanım |
|---|---|---|---|
| GameTraceChannel1 | `EGECollision::Projectile` | Block | Mermi süpürmeleri |
| GameTraceChannel2 | `EGECollision::Interaction` | Ignore | Kapı, pano, şarjör taraması |
| GameTraceChannel3 | `EGECollision::WeaponClearance` | Block | Namlunun duvara gömülmesini önleme |

Yüzeyler (`EGESurface::`): Concrete, Drywall, Wood, MetalThin, MetalThick, MetalGrate, Glass, GlassDebris, WetConcrete, WoodDebris, Mud, Water, Flesh, BodyArmor. Balistik (delme/sekme), ayak sesi ve isabet efektleri aynı listeyi kullanır.

## Harici içerik stratejisi

**Kural:** kendi ürettiğimiz her asset `Content/EGE/` altında durur. `Content/` altındaki diğer her şey haricidir.

`.gitignore` bunu beyaz liste olarak uygular (`/Content/*` dışlanır, `!/Content/EGE/` geri alınır). Böylece Fab eklentisi, Launcher ya da elle içe aktarma bir paketi nereye koyarsa koysun repoya girmez; paketleri taşımak gerekmez.

| Klasör | Kaynak |
|---|---|
| `Content/Fab/`, `Content/Megascans/`, `Content/MSPresets/` | Editördeki Fab penceresi |
| `Content/<PaketAdı>/` | Launcher → Add to Project |
| `Content/External/` | Fab dışından elle içe aktarılanlar (Poly Haven, ambientCG, ses kütüphaneleri) |

**Bedeli:** `Content/EGE/` içindeki bir harita harici bir mesh'e referans verir. Repoyu klonlayan kişi aynı paketi aynı yola kurmadıkça o referans kırık görünür. Bunu yönetmek için:

1. Projeye eklenen her paket `Tools/ExternalAssets.manifest.json` dosyasına yazılır (ad, kaynak bağlantısı, lisans, yol, kalite kademesi).
2. `Tools/Check-ExternalAssets.ps1` eksik ve kayıtsız paketleri listeler.
3. Paketler indirildikleri yolda bırakılır; Content Browser'da taşınmaz. Taşınan paket yeniden indirildiğinde eski yoluna döner ve referanslar kopar.

**Yedek:** harici klasörler Git'te olmadığı için diskin bozulması halinde yeniden indirilmeleri gerekir. Paketler Fab kütüphanende kaldığı sürece bu yalnızca zaman kaybıdır; Fab dışı kaynaklardan gelenleri (`Content/External/`) ayrıca yedekle.

## GitHub sınırları

- Git LFS: ücretsiz hesapta 10 GiB depolama ve ayda 10 GiB indirme (hesabının güncel kotası: GitHub → Settings → Billing). Harici içerik repoda olmadığı için proje asset'leri bu sınırın çok altında kalır.
- Git LFS dosya başına en fazla 2 GB (ücretsiz hesap).
- Releases: dosya başına en fazla 2 GiB, toplam boyut sınırı yok. Paketlenmiş oyun 2 GiB'ı aşarsa Faz 8'de kurulum dosyası parçalı üretilecek (Inno Setup disk spanning: `Setup.exe` + `.bin` parçaları) ve portable sürüm çok parçalı arşiv olacak.

## İkili asset'ler hakkında

Materyal grafikleri, Widget Blueprint'ler, Behavior Tree'ler, haritalar `.uasset` / `.umap` biçimindedir; metin olarak yazılamazlar. Kural: bir asset kodla üretilebiliyorsa kodla üretilir. Mantık C++ tarafında tutulur; arayüz C++ ile kurulur; haritalar ve materyaller `Tools/Editor/` altındaki Python betikleriyle editörde arayüzsüz üretilir (`Bootstrap.ps1` çalıştırır). Editörde elle yapılması kaçınılmaz olan işler ilgili fazın kurulum belgesinde adım adım yazılır.

## Kaynaklar

- GitHub Git LFS kotaları: https://docs.github.com/en/billing/concepts/product-billing/git-lfs
- GitHub Releases sınırları: https://docs.github.com/en/repositories/releasing-projects-on-github/about-releases
- Git LFS dosya boyutu sınırı: https://docs.github.com/articles/about-large-file-storage
