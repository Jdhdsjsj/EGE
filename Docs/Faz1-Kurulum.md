# Faz 1 — Kurulum, editör adımları ve doğrulama

> **Güncelleme (22 Aralık 2026):** Hedef motor sürümü **5.9** oldu. Bu belgedeki "5.8" ifadeleri 5.9 olarak okunmalı; 5.9'un araç zinciri ve SDK gereksinimleri `AGENTS.md` içinde.

Bu fazın sonunda elinde şunlar olur: derlenen bir C++ projesi, Lumen + Nanite + Virtual Shadow Maps + TSR açık bir render hattı, C++ ile tanımlı Enhanced Input, içinde yürüyebildiğin bir test haritası ve GitHub'daki `EGE` deposuna bağlı bir Git + LFS yapısı.

Bodycam görüntüsü, silah, düşman bu fazda **yok**; onlar Faz 2-6.

> **Açık not:** Buradaki C++ kodu bir Unreal Engine kurulumunda derlenip denenmedi; yazıldığı ortamda motor yoktu. Kod 5.4-5.9 arasında değişmeyen API'lerle yazıldı, ama ilk derlemede hata çıkarsa Visual Studio'nun **Output** penceresindeki ilk `error` satırını aynen gönder, düzeltirim.

---

## 1. Ön koşullar

| Araç | Sürüm | Not |
|---|---|---|
| Epic Games Launcher | Güncel | Eski Launcher sürümleriyle yapılan 5.8/5.9 kurulumları eksik bileşenle gelebiliyor; önce Launcher'ı güncelle. |
| Unreal Engine | **5.8.x** | Launcher → Unreal Engine → Library → `+` → sürüm listesinden 5.8. |
| Visual Studio | 2022 (17.14 veya üstü) **ya da** 2026 | Community sürümü ücretsiz. |
| Git | Güncel | Git for Windows, Git LFS'i de içinde getirir. |
| GitHub CLI | Güncel | `gh` |

**Neden 5.8, neden 5.9 değil?** 5.9 çok yeni (10 Aralık 2026) ve getirdikleri ağırlıkla yapay zekâ araçları, Python API'leri ve web dışa aktarımı; bu projenin ihtiyacı olan render, girdi ve ses tarafında 5.8'e göre bir şey eklemiyor. 5.8 altı aydır kullanımda ve düzeltme sürümleri çıkmış durumda. Kod sürüme bağlı değil: 5.9 kuruluysa `.uproject` dosyasına sağ tıkla → **Switch Unreal Engine version** ile geçebilirsin.

**Disk:** motor, Visual Studio, shader önbelleği ve Megascans paketleri birlikte hızla büyür. Kaba bir kural olarak en az 100 GB boş alan ayır; motorun kendisi onlarca GB'lık bir indirmedir.

### Visual Studio

Visual Studio Installer'da:

1. **Workloads** sekmesinde **Game development with C++** ve **Desktop development with C++** kutularını işaretle.
2. Sağdaki **Installation details** panelinde *Game development with C++* altında şunları aç: **C++ profiling tools**, **C++ AddressSanitizer**, **Windows 10 veya 11 SDK**, **Unreal Engine installer**.
3. Kur.

UE 5.8 için Epic'in önerdiği derleyici sürümleri MSVC **14.44** (VS 2022) veya **14.50** (VS 2026). Derleme "Unable to find valid 14.xx C++ Toolchain" benzeri bir hata verirse, hata mesajındaki sürümü Visual Studio Installer → **Individual components** altında aratıp kur.

### Git, Git LFS, GitHub CLI

PowerShell'de:

```powershell
winget install --id Git.Git -e
winget install --id GitHub.cli -e
```

Terminali kapatıp aç, sonra:

```powershell
git lfs install
git config --global user.name "Adın"
git config --global user.email "eposta@adresin"
gh auth login
```

`gh auth login` soruları: **GitHub.com** → **HTTPS** → **Login with a web browser**.

### Hepsini tek komutla denetle

Proje klasörünü yerleştirdikten sonra (bölüm 2):

```powershell
.\Tools\Check-Prereqs.ps1
```

Betik hiçbir şeyi değiştirmez; eksik olanı ve nasıl giderileceğini yazar. "running scripts is disabled" hatası alırsan o pencere için izin ver:

```powershell
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
```

---

## 2. Projeyi yerleştir

1. Projeyi **kısa, boşluksuz ve Türkçe karakter içermeyen** bir yola al. Örnek: `D:\Dev\EGE`. En temiz yol depoyu klonlamaktır (uzak deponun adı `EGE` olur):

   ```powershell
   git lfs install
   git clone -o EGE https://github.com/Jdhdsjsj/EGE.git D:\Dev\EGE
   ```

   Zip'ten kuracaksan içindeki `EGE` klasörünü aynı yola aç.
   - `C:\Users\<ad>\Masaüstü\Oyun Projem\...` gibi yollar Unreal'ın derleme araçlarında hataya yol açabilir.
   - OneDrive ile eşitlenen klasörlerden (Masaüstü, Belgeler) uzak dur; eşitleme derleme dosyalarını kilitler.
2. Antivirüsün varsa şu klasörleri taramadan muaf tut; aksi halde derleme ve shader derlemesi belirgin biçimde yavaşlar:
   - Proje klasörü (`D:\Dev\EGE`)
   - Motor klasörü (`C:\Program Files\Epic Games\UE_5.8`)
   - `%LOCALAPPDATA%\UnrealEngine`

---

## 3. Derle ve aç

1. `EGEBodycam.uproject` dosyasına sağ tıkla → **Generate Visual Studio project files**.
   - Menüde bu seçenek yoksa Epic Games Launcher'ı bir kez aç-kapat; dosya ilişkilendirmesini o kurar.
2. Oluşan `EGEBodycam.sln` dosyasını Visual Studio ile aç. Eksik bileşen uyarısı çıkarsa **Install**'a bas.
3. Üstteki yapılandırma kutularını **Development Editor** ve **Win64** yap.
4. **Build → Build Solution** (`Ctrl+Shift+B`). İlk derleme birkaç dakika sürer.
5. Derleme `Build succeeded` ile bitince `EGEBodycam.uproject` dosyasına çift tıkla.

İlk açılışta:

- Sağ altta **Compiling Shaders** sayacı görünür. Bu ilk seferde uzun sürer (donanım ray tracing açık olduğu için daha da uzun); bitmesini bekle.
- `L_Dev_Sandbox` haritasının bulunamadığına dair bir uyarı çıkar. Beklenen bir durum: haritayı adım 9'da sen oluşturacaksın.

---

## 4. Editör adımları

### A. Ayarların yüklendiğini doğrula

Bu ayarlar `Config/` altındaki dosyalardan gelir; bir şey değiştirmen gerekmez, yalnızca doğru göründüklerini kontrol et. **Edit → Project Settings**:

1. **Engine → Rendering**
   - *Global Illumination* → Dynamic Global Illumination Method: **Lumen**
   - *Reflections* → Reflection Method: **Lumen**
   - *Lumen* → Use Hardware Ray Tracing when available: **açık** · Software Ray Tracing Mode: **Global Tracing**
   - *Hardware Ray Tracing* → Support Hardware Ray Tracing: **açık**
   - *Shadows* → Shadow Map Method: **Virtual Shadow Maps**
   - *Nanite* → Nanite: **açık**
   - *Default Settings* → Anti-Aliasing Method: **Temporal Super-Resolution (TSR)** · Auto Exposure: **açık**
   - *Lighting* → Allow Static Lighting: **kapalı**
2. **Platforms → Windows**
   - Default RHI: **DirectX 12**
   - D3D12 Targeted Shader Formats: yalnızca **SM6** işaretli
3. **Engine → Input** → Default Player Input Class: **EnhancedPlayerInput** · Default Input Component Class: **EnhancedInputComponent**
4. **Engine → Physics** → *Physical Surface* listesinde **14** satır (Concrete … BodyArmor)
5. **Engine → Collision** → *Trace Channels* altında **Projectile**, **Interaction**, **WeaponClearance**
6. **Engine → Audio** → *Quality* altında tek satır, Max Channels **64**
7. **Game → EGE Input** → W/S/A/D tuşları ve Look Sensitivity görünüyor
8. **Edit → Plugins**: *Enhanced Input*, *Niagara*, *MetaSound* ve *Fab* etkin

### B. Geliştirme haritasını oluştur

9. **File → New Level → Basic → Create**. Hemen **File → Save Current Level As…** ile `Content/EGE/Maps/Dev/` klasörüne **`L_Dev_Sandbox`** adıyla kaydet.
   - *Open World* şablonlarını seçme: onlar World Partition kullanır; 80 × 80 metrelik tek bir bina için gereksiz karmaşıklık getirir.
10. **Window → Env. Light Mixer**'ı aç. Sky Light, Atmospheric Light, Sky Atmosphere, Volumetric Cloud ve Height Fog satırlarının hepsinde aktör olmalı; eksik olanın yanındaki **Create** düğmesine bas.
11. Outliner'da şu aktörleri seç ve Details panelinde ayarla:
    - **SkyLight** → Real Time Capture: **açık**
    - **ExponentialHeightFog** → Volumetric Fog: **açık**
    - **DirectionalLight** → Mobility: **Movable**
12. **Place Actors** panelinden (**Window → Place Actors**) bir **Post Process Volume** sürükle; adını `PPV_Global` yap. Details:
    - Infinite Extent (Unbound): **açık**
    - *Exposure* → Metering Mode: **Auto Exposure Histogram**
    - Diğer değerlere dokunma; lens ve pozlama ayarı Faz 2'nin işi.
13. Hacimsel ışığı görmek için bir **Spot Light** ekle: Mobility **Movable**, Intensity'yi yükselt, Volumetric Scattering Intensity'yi **2** yap, zemine doğru çevir. Sisin içinde ışık hüzmesi görmelisin.
14. **Ctrl+S** ile kaydet.

### C. Fab ve harici içerik akışını dene

15. **Window → Fab**'ı aç (ya da Content Drawer'daki **Fab** düğmesi) ve Epic hesabınla giriş yap.
16. Arama kutusuna `concrete barrier` yaz, yayıncısı **Quixel Megascans** olan bir 3B asset seç, kalite kademesini **Medium** bırak ve **Add to Project**'e bas.
    - 5.8'de bazı kullanıcılar Fab penceresinin *My Library* bölümünde Megascans'in görünmediğini bildiriyor. Kütüphane yerine doğrudan arama yap; o da olmazsa Launcher'daki **Fab** sekmesinden **Add to Project** kullan.
17. İndirilen asset'in Content Browser'da nereye düştüğüne bak (genellikle `Content/Fab/…`) ve haritaya sürükle.
18. Aynı paketi `Tools/ExternalAssets.manifest.json` dosyasındaki `packs` listesine ekle (`example` bloğunu kopyalayıp doldur).

### D. Görsel doğrulama

Viewport'un sol üstündeki **Lit** menüsünden:

19. **Lumen → Overview**: Lumen sahnesi ve yüzey önbelleği görünmeli.
20. **Nanite Visualization → Overview**: adım 16'da eklediğin Megascans asset'i renkli üçgen kümeleri olarak görünmeli.
21. **Virtual Shadow Map → Cached Page**: gölge sayfaları renkli karolar olarak görünmeli.
22. **Lit**'e geri dön.

### E. Oyna

23. **Window → Output Log**'u aç, süzgeç kutusuna `LogEGE` yaz.
24. **Play** (`Alt+P`). Viewport'a tıkla; `W` `A` `S` `D` ile yürü, fareyle bak. `Esc` ile çık.
25. Output Log'da şu satırlar olmalı:

```
LogEGE: [Validation] Graphics RHI: DirectX 12
LogEGE: [Validation] OK   r.DynamicGlobalIlluminationMethod = 1 (Lumen global illumination)
LogEGE: [Validation] OK   r.ReflectionMethod = 1 (Lumen reflections)
LogEGE: [Validation] OK   r.GenerateMeshDistanceFields = 1 (Mesh distance fields (software Lumen))
LogEGE: [Validation] OK   r.RayTracing = 1 (Hardware ray tracing support)
LogEGE: [Validation] OK   r.Lumen.HardwareRayTracing = 1 (Lumen uses hardware ray tracing when available)
LogEGE: [Validation] OK   r.Nanite.ProjectEnabled = 1 (Nanite)
LogEGE: [Validation] OK   r.Shadow.Virtual.Enable = 1 (Virtual Shadow Maps)
LogEGE: [Validation] OK   r.AntiAliasingMethod = 4 (Temporal Super Resolution)
LogEGE: [Validation] OK   r.AllowStaticLighting = 0 (Static lighting disabled)
LogEGE: [Validation] OK   14 physical surface types match
LogEGE: [Validation] OK   3 trace channels match
LogEGE: [Validation] Project configuration OK (0 problems).
LogEGE: [Input] IMC_Default built in C++ (IA_Move, IA_Look).
LogEGE: [Input] Default mapping context applied (priority 0).
```

Kırmızı `FAIL` satırı varsa hangi ayarın tutmadığını söyler. `SKIP` satırı o ayarın kurulu motor sürümünde bulunmadığı anlamına gelir; hata değildir.

### F. Performansa ilk bakış

Oyun çalışırken `` ` `` (ters tırnak) tuşuyla konsolu aç:

26. `stat fps` ve `stat unit` yaz. *Frame*, *Game*, *Draw*, *GPU* sürelerini not et.
27. Donanım ve yazılım Lumen'i karşılaştır:
    - `r.Lumen.HardwareRayTracing 0` → yazılım
    - `r.Lumen.HardwareRayTracing 1` → donanım
28. Kalite kademelerini dene:
    - `sg.GlobalIlluminationQuality 3` ve `sg.ReflectionQuality 3` → Epic (30 fps hedefli)
    - `sg.GlobalIlluminationQuality 2` ve `sg.ReflectionQuality 2` → High (60 fps hedefli)
    - `sg.GlobalIlluminationQuality 1` ve `sg.ReflectionQuality 1` → Medium, 5.8'deki "Lumen Lite"
29. `r.ScreenPercentage 67` yazarak TSR'ın düşük çözünürlükten yükseltmesini dene; `r.ScreenPercentage 100` ile geri al.

**RTX 4050 (6 GB VRAM) için beklenti:** 1080p'de 60 fps hedefi büyük olasılıkla *High* kademe + yazılım Lumen + %67 civarı ekran yüzdesiyle tutar; donanım ray tracing 6 GB VRAM'i zorlayabilir. Bu bir tahmin, ölçüm değil — adım 26-29'daki sayıları bana gönderirsen Faz 2'den itibaren varsayılanları ona göre ayarlarım. Proje varsayılanı şimdilik istediğin gibi "donanım destekliyorsa HWRT" olarak duruyor; makineye özel kalıcı profil Faz 7'nin işi.

---

## 5. Git, LFS ve GitHub

`Jdhdsjsj/EGE` deposu herkese açık ve Faz 1 iskeleti `main` dalında duruyor.

**Depoyu klonladıysan** (bölüm 2) bağlantı hazırdır; yapacak bir şey yok. Değişikliklerini göndermek için bu bölümün sonundaki üç komut yeter.

**Zip'ten kurduysan** yerel klasörü depoya bağlamak için:

```powershell
cd D:\Dev\EGE
.\Tools\InitRepo.ps1 -MergeRemote
```

Betik sırasıyla araçları ve `gh` oturumunu denetler, yerel depoyu kurar, Git LFS'i etkinleştirir, eklenen dosyaları denetler (derleme klasörü, harici içerik ya da LFS'siz büyük dosya varsa durur), commit atar, `EGE` adlı uzak depoya bağlanır ve `main` dalını push eder. `-MergeRemote`, depodaki mevcut geçmişi yerel klasörünle birleştirir. Zorla push yapmaz; tekrar çalıştırmak güvenlidir.

Betik herhangi bir nedenle çalışmazsa aynı işi elle yapan komutlar:

```powershell
cd D:\Dev\EGE
git init -b main
git lfs install
git add -A
git status                     # Binaries, Intermediate, Saved, Content/Fab listede OLMAMALI
git commit -m "Yerel kurulum"
gh auth setup-git
git remote add EGE https://github.com/Jdhdsjsj/EGE.git
git pull EGE main --no-rebase --allow-unrelated-histories --no-edit   # depodaki geçmişle birleştir
git push -u EGE main
```

Sonraki her değişiklikte:

```powershell
git add -A
git commit -m "ne değişti"
git push
```

**Depo herkese açık.** Bu, Releases'tan herkesin `.exe` indirebilmesi için gerekli; ama aynı zamanda repoya giren her dosyayı herkesin görmesi demek. Fab ve Megascans asset'lerini repoya koyma (`.gitignore` bunu zaten engelliyor): lisansları ham dosyaların yeniden dağıtımına izin vermez.

---

## 6. Doğrulama listesi

Faz 1'i bitmiş saymak için hepsi tutmalı:

**Derleme**
- [ ] `.\Tools\Check-Prereqs.ps1` hatasız bitiyor.
- [ ] Visual Studio'da *Development Editor / Win64* derlemesi `Build succeeded` veriyor.
- [ ] Editör açılıyor, shader derlemesi bitiyor, Message Log'da kırmızı hata yok.

**Ayarlar**
- [ ] Project Settings'te adım 1-8'deki değerler görünüyor.
- [ ] Output Log'da `[Validation] Project configuration OK (0 problems).` satırı var.
- [ ] `[Validation] Graphics RHI` satırı DirectX 12 gösteriyor.

**Render**
- [ ] Lumen, Nanite ve Virtual Shadow Map görselleştirmeleri (adım 19-21) dolu görünüyor.
- [ ] Spot ışığın sisin içindeki hüzmesi görünüyor (adım 13).
- [ ] Önce gökyüzüne, sonra zemindeki gölgeye bakınca görüntünün parlaklığı bir anda değil, kısa bir gecikmeyle uyum sağlıyor (otomatik pozlama çalışıyor).

**Girdi**
- [ ] Play'de W/A/S/D ile yürünüyor, fare bakışı doğru yönde.
- [ ] Project Settings → Game → EGE Input'ta *Invert Look Y* açılıp Play yeniden başlatılınca dikey bakış ters dönüyor.
- [ ] Content Browser'da `IA_` ya da `IMC_` asset'i **yok** (hepsi kodda).

**Git**
- [ ] `git status` temiz; `git ls-files` çıktısında `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, `.sln` yok.
- [ ] `git ls-files Content` yalnızca `Content/EGE/` altını listeliyor; adım 16'da eklenen Megascans asset'i listede yok.
- [ ] `git lfs ls-files` çıktısında `L_Dev_Sandbox.umap` var.
- [ ] `.\Tools\Check-ExternalAssets.ps1` "manifestle uyumlu" diyor.
- [ ] GitHub'da `Jdhdsjsj/EGE` sayfasında README görünüyor.

---

## 7. Sorun giderme

| Belirti | Çözüm |
|---|---|
| Çift tıklayınca "The following modules are missing or built with a different engine version" | **Yes** de. Derleme başarısız olursa `.sln` dosyasını aç, Visual Studio'da derle ve Output penceresindeki ilk `error` satırına bak. |
| "Unable to find valid 14.xx C++ Toolchain" | Visual Studio Installer → Modify → Individual components → mesajdaki MSVC sürümünü kur. |
| `.uproject` sağ tık menüsünde *Generate Visual Studio project files* yok | Epic Games Launcher'ı bir kez aç. Olmazsa `.uproject` → **Open with** → `UnrealVersionSelector`. |
| Editör sürüm seçmeni istiyor | Kurulu sürüm 5.8 değil. Listeden kurulu olanı seç; kod sürüme bağlı değil. |
| İlk açılış çok uzun sürüyor | Shader derlemesi. Bir kereliktir; sonraki açılışlar önbellekten gelir. |
| "Failed to load map … L_Dev_Sandbox" | Harita henüz yok; adım 9. |
| Fare çok hızlı / yavaş | Project Settings → Game → EGE Input → Look Sensitivity. |
| Editör viewport'u akıcı değil | Konsola `r.Lumen.HardwareRayTracing 0` yaz; **Settings → Engine Scalability Settings**'i *High* yap. |
| PowerShell "running scripts is disabled" | `Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass` |
| `git push` kimlik soruyor veya reddediyor | `gh auth status` ile oturumu denetle, sonra `gh auth setup-git`. |

---

## Ek: DefaultEngine.ini ayarları

Editör bu dosyayı yeniden kaydederken yorum satırlarını silebilir; gerekçeler burada da dursun.

| Ayar | Değer | Neden |
|---|---|---|
| `r.DynamicGlobalIlluminationMethod` | 1 | Lumen GI |
| `r.ReflectionMethod` | 1 | Lumen yansımaları |
| `r.GenerateMeshDistanceFields` | True | Yazılım Lumen bunu şart koşar; donanım RT olmayan kartlarda geri düşüş yolu |
| `r.Lumen.TraceMeshSDFs` | 0 | Yazılım izlemede hızlı kip (Global Tracing) |
| `r.Lumen.HardwareRayTracing` | True | GPU destekliyorsa donanım, desteklemiyorsa kendiliğinden yazılım |
| `r.Lumen.HardwareRayTracing.LightingMode` | 0 | Surface Cache: en hızlı ışıklandırma kipi |
| `r.RayTracing` | True | Donanım ray tracing desteği derlenir |
| `r.SkinCache.CompileShaders` | True | Karakter ve kolların ray tracing sahnesine girmesi için gerekli |
| `r.PathTracing` | False | Kullanılmıyor; shader derleme süresini kısaltır |
| `r.Nanite.ProjectEnabled` | True | Nanite |
| `r.Shadow.Virtual.Enable` | 1 | Virtual Shadow Maps |
| `r.AntiAliasingMethod` | 4 | TSR |
| `r.AllowStaticLighting` | False | Tamamen dinamik ışık; lightmap permütasyonları derlenmez |
| `r.DefaultFeature.AutoExposure.Method` | 0 | Histogram tabanlı otomatik pozlama |
| `r.DefaultFeature.LocalExposure.*` | 1.0 | Local Exposure kapalı: gerçek bodycam sensörü parlak pencereyi patlatır, gölgeyi ezer |
| `r.DefaultFeature.AmbientOcclusion` | False | Lumen varken ekran-uzayı AO gereksiz |
| `r.CustomDepth` | 3 | Stencil ile birlikte; Faz 2+ post-process maskeleri |
| `r.VirtualTextures` | True | 4K/8K Megascans dokularında VRAM baskısını azaltır |
| `DefaultGraphicsRHI` | DX12 | Nanite ve VSM için gerekli |
| `D3D12TargetedShaderFormats` | SM6 | Aynı |
| `D3D11TargetedShaderFormats` | (boş) | DX11 hedefi yok: cook süresi ve paket boyutu düşer |
| `AudioSampleRate` | 48000 | |
| `QualityLevels … MaxChannels` | 64 | Dar mekânda eşzamanlı ses sayısı (motor varsayılanı 32) |
| `NumStoppingSources` | 16 | Kesilen silah kuyruklarının tık yapmadan sönmesi |
| `PhysicalSurfaces` | 14 tür | Balistik, ayak sesi ve isabet efektlerinin ortak tablosu |
| `DefaultChannelResponses` | 3 kanal | Projectile, Interaction, WeaponClearance |

Enhanced Input sınıfları `DefaultEngine.ini` içinde **değil**, `Config/DefaultInput.ini` içindedir: motor `[/Script/Engine.InputSettings]` bölümünü yalnızca oradan okur.

DLSS ve FSR ayrı eklentilerdir ve repoya girmez. Varsayılan yükseltici TSR'dır; bu eklentiler `Plugins/ThirdParty/` altına konursa Faz 7'deki grafik ayarları menüsü onları seçenek olarak gösterecek.

---

## Kaynaklar

- Unreal Engine 5.9 duyurusu ve bilinen sorunlar: https://forums.unrealengine.com/t/unreal-engine-5-9-released/2880274
- Visual Studio kurulumu ve sürüm uyumluluğu: https://dev.epicgames.com/documentation/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine
- UE 5.8 için önerilen MSVC sürümleri (Epic yanıtı): https://forums.unrealengine.com/t/ue-5-8-fails-to-compile-with-visual-studio-2026-hash-map-missing-source-fix/2732357
- Lumen ayarları: https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-global-illumination-and-reflections-in-unreal-engine
- Lumen performans rehberi ve Lumen Lite: https://dev.epicgames.com/documentation/unreal-engine/lumen-performance-guide-for-unreal-engine
- Fab penceresi: https://dev.epicgames.com/documentation/unreal-engine/fab-window-in-unreal-engine
- Fab eklentisinde Megascans sorunu (kullanıcı bildirimi): https://forums.unrealengine.com/t/fab-plugin-issue-with-megascan-assets/2709433
