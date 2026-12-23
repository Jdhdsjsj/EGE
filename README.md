# EGE Bodycam

Unreal Engine 5 ile geliştirilen, fotogerçekçi ve taktiksel bir **bodycam FPS** dikey dilimi. Arcade bir nişancı değil: göğüs kamerası optiği, fiziksel balistik, akustik ve yakın mesafe (CQB) yapay zekâsıyla gerçek bir vücut kamerası kaydı hissi hedefler.

> **Durum (23 Aralık 2026): Faz 1-7 Unreal Engine 5.9 ile derlendi ve Win64 Shipping olarak paketlendi.** Paketlenmiş oyun gerçek render ile açılıp 90 saniye çalıştı ve hatasız kapandı; bir insan tarafından baştan sona oynanmadı. Düşmanlar motorun mankeniyle insan figürü, yüzeyler gürültüyle üretilen materyal; harita geometrisi kutulardan oluşur, doku ve silah modeli yoktur. GitHub Releases yayını, bilgisayarda GitHub CLI oturumu açılmasını bekliyor. Ayrıntı: [Docs/Durum-Ozeti.md](Docs/Durum-Ozeti.md), [Docs/Yerel-Denetim-Notlari.md](Docs/Yerel-Denetim-Notlari.md).

## Son sürümü indir

**[⬇ Son Sürüm `.exe` İndir](https://github.com/Jdhdsjsj/EGE/releases/latest)**

Releases sayfasında iki dosya olacak:

| Dosya | Ne için |
|---|---|
| `EGE-Bodycam-vX.Y.Z-Setup.exe` | Kurulum sihirbazı: masaüstü kısayolu, başlat menüsü, kaldırma desteği |
| `EGE-Bodycam-vX.Y.Z-Portable.zip` | Kurulumsuz: klasöre aç, `EGEBodycam.exe` dosyasını çalıştır |

Henüz yayınlanmış sürüm yoksa bağlantı boş bir sayfa açar.

## Oyun

- **Mekân:** Terk edilmiş liman deposu ve idari bina — iki kat, bodrum, yağmurlu açık avlu.
- **Görev:** Brifing → giriş noktası seçimi → silahlı şüphelileri etkisiz hale getirme veya yakalama → rehineyi güvenceye alma → tahliye.
- **Arayüz:** Nişangâh, can barı, mermi sayacı, minimap yok. Ekranda yalnızca bodycam damgası.
- **Kamera:** Göz değil göğüs hizası; fıçı distorsiyonlu geniş açı lens, gecikmeli otomatik pozlama, sensör kumu.
- **Silah:** Serbest nişan (namlu ekranda bağımsız gezer), fiziksel mermi, delme ve sekme.
- **Düşman:** Sese, ışığa ve ölü arkadaşına tepki veren; siper alan, kuşatan, bazen teslim olan yapay zekâ.

## Sistem gereksinimleri

Bunlar **hedef** değerlerdir; henüz ölçülmedi. Faz 7'deki performans çalışmasından sonra gerçek ölçümlerle güncellenecek.

| | En az (hedef) | Önerilen (hedef) |
|---|---|---|
| İşletim sistemi | Windows 10 64-bit (22H2) | Windows 11 64-bit |
| Ekran kartı | DirectX 12 + Shader Model 6 destekli, 6 GB VRAM | Donanım ray tracing destekli, 8 GB+ VRAM |
| Bellek | 16 GB | 32 GB |
| Depolama | SSD | NVMe SSD |

DirectX 11 desteklenmez: Nanite ve Virtual Shadow Maps, DirectX 12 gerektirir.

## Kontroller

| Eylem | Tuş | Faz |
|---|---|---|
| Hareket | `W` `A` `S` `D` | 1 ✅ |
| Bakış / nişan | Fare | 1 ✅ |
| Sprint (basılı tut, yalnızca ileri) | `Sol Shift` | 3 |
| Yavaş, sessiz yürüyüş (basılı tut) | `Sol Alt` | 3 |
| Çömelme | `Sol Ctrl` | 3 |
| Yüzüstü yatma | `Z` | 3 |
| Köşeden kademeli eğilme (basılı tuttukça artar) | `Q` / `E` | 3 |
| Etkileşim: kapıyı itme, teslim olanı kelepçeleme, şalter, rehineyi güvene alma | `F` | 3, 6, 7 |
| Kapıyı santim santim aralama / kapatma | Kapıya bakarken fare tekerleği | 3 |
| Kapıyı tekmeleyerek kırma | `Space` | 3 |
| Ateş | Sol tık | 4 |
| Gez-arpacık (ADS) | Sağ tık (basılı tut) | 4 |
| Taktik şarjör değişimi (eski şarjör yelekte kalır) | `R` | 4 |
| Hızlı şarjör değişimi (eski şarjör yere düşer) | `R` `R` | 4 |
| Şarjör doluluk kontrolü | `R` basılı tut | 4 |
| Silahı indir / kaldır | `X` | 4 |
| Atış seçici (emniyet, tek, seri) | `B` | 4 |
| Taktik fener | `T` | 4 |
| Lazer işaretleyici | `L` | 4 |
| Turnike (en çok kanayan uzva) | `G` | 5 |
| Bandaj (en çok kanayan yaraya) | `H` | 5 |

Tuşlar kodda sabit değildir: **Project Settings → Game → EGE Input**.

## Geliştiriciler için

### Gerekenler

- Unreal Engine **5.9** (Epic Games Launcher)
- Visual Studio 2022 (17.14+) veya 2026, **Game development with C++** iş yükü
- Git, Git LFS, GitHub CLI

Tek komutla kurulum, derleme ve doğrulama (eksik ön koşulları winget ile kurar):

```powershell
.\Tools\Bootstrap.ps1
```

Yalnızca denetlemek için (hiçbir şey kurmaz): `.\Tools\Check-Prereqs.ps1`

### Paketleme ve yayın

```powershell
.\Tools\BuildAndPackage.ps1                  # Dist\Windows + Setup.exe + Portable.zip
.\Tools\PublishRelease.ps1 -Version v0.1.0   # sürümü yazar, paketler, GitHub Releases'a yükler
```

Yerel yapay zekâ ajanları için çalışma kuralları: [AGENTS.md](AGENTS.md)

### Elle derleme

```powershell
git lfs install
git clone https://github.com/Jdhdsjsj/EGE.git D:\Dev\EGE
cd D:\Dev\EGE
```

1. `EGEBodycam.uproject` dosyasına sağ tıkla → **Generate Visual Studio project files**.
2. Oluşan `EGEBodycam.sln` dosyasını aç, yapılandırmayı **Development Editor / Win64** seç, **Build**.
3. `EGEBodycam.uproject` dosyasına çift tıkla.

Ayrıntılı kurulum, editör adımları ve doğrulama listesi: [Docs/Faz1-Kurulum.md](Docs/Faz1-Kurulum.md)

### Harici içerik (önemli)

Bu repoda **yalnızca `Content/EGE/`** izlenir. Fab ve Megascans'ten gelen her şey (`Content/Fab/`, `Content/External/` …) `.gitignore` ile dışlanır, çünkü:

1. Bu paketler onlarca GB tutar ve Git LFS kotasını tüketir.
2. Fab lisansı asset'lerin ham halini herkese açık bir repoda yeniden dağıtmaya izin vermez.

Klonladıktan sonra hangi paketlerin eksik olduğunu görmek için:

```powershell
.\Tools\Check-ExternalAssets.ps1
```

Paket listesi: [Docs/Asset-Listesi.md](Docs/Asset-Listesi.md) · Kayıt: `Tools/ExternalAssets.manifest.json`

### Depo düzeni

```
Config/      Motor, oyun ve girdi ayarları
Shaders/     HLSL (lens modeli); motor bu klasörü /Project yoluna bağlar
Source/      C++ kaynak kodu (tek runtime modül: EGEBodycam)
Content/EGE  Projeye ait asset'ler (Git LFS)
Docs/        Kurulum, mimari, asset listesi
Tools/       PowerShell betikleri (kurulum, derleme, paketleme, yayın) ve editör Python betikleri
```

Mimari ve adlandırma kuralları: [Docs/Mimari.md](Docs/Mimari.md)

## Yol haritası

| Faz | Kapsam | Durum |
|---|---|---|
| 1 | Proje kurulumu, render ayarları, klasör mimarisi, Git/LFS | Yazıldı, derlenmedi |
| 2 | Bodycam kamera: lens materyali, otomatik pozlama, sarsıntı, REC arayüzü | Yazıldı, derlenmedi |
| 3 | Ağırlıklı hareket, eğilme, fiziksel kapı ve etkileşim | Yazıldı, derlenmedi |
| 4 | Serbest nişan, prosedürel silah, balistik ve delme | Yazıldı, derlenmedi |
| 5 | Bölgesel hasar, yelek, kanama ve travma | Yazıldı, derlenmedi |
| 6 | CQB yapay zekâsı ve akustik | Yazıldı, derlenmedi |
| 7 | Liman deposu haritası, görev akışı, performans | Yazıldı, derlenmedi; performans ölçülmedi |
| 8 | Paketleme, kurulum sihirbazı, GitHub Releases | Betikler yazıldı, henüz çalıştırılmadı |

## Lisans

Henüz bir lisans seçilmedi; seçilene kadar kaynak kodun tüm hakları saklıdır. Üçüncü taraf asset'ler kendi lisanslarına tabidir ve bu repoda yer almaz.
