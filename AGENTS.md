# Yerel ajan talimatı

Bu dosya, depoyu bu bilgisayarda açan yapay zekâ ajanı (Antigravity ve benzerleri) içindir.

## İş bölümü

| Taraf | Ne yapar | Ne yapamaz |
|---|---|---|
| **Bulut (Claude)** | Kodu, betikleri, belgeleri yazar ve `main` dalına gönderir. | Windows komutu çalıştıramaz, Unreal Engine ile derleyemez, paketleyemez. |
| **Yerel (sen)** | Bu makinede kurar, derler, derleme hatalarını düzeltir, paketler, yayınlar; sonucu depoya geri yazar. | Mimariyi değiştirmez, yeni özellik yazmaz. |

Proje sahibi elle hiçbir komut çalıştırmayacak. Yalnızca aşağıdaki "İnsan adımları" ona aittir.

## Şu anki durum

Faz 1-7'nin bütün kodu ve Faz 8'in betikleri `main` dalında; **hiçbiri derlenmedi**. Ayrıntı: `Docs/Durum-Ozeti.md`. Bu oturumun işi, sırayla:

1. İnsan adımları tamam mı bak (Unreal Engine 5.8 kurulu mu, `gh` oturumu açık mı). Değilse proje sahibine tek cümleyle söyle ve motoru gerektirmeyen işlere devam et.
2. `Tools\Bootstrap.ps1` çalıştır. İlk derlemede hata çıkması beklenir: 36 `.cpp` dosyasının hiçbiri gerçek Unreal başlıklarına karşı derlenmedi. "Hata düzeltme" kurallarıyla düzelt, yeniden çalıştır; sıfır dönene kadar tekrarla.
   Hataları bağımlılık sırasıyla ele al, böylece bir düzeltme sonrakileri de çözer:
   `Core` → `Input` → `Camera` → `Movement` → `Interaction` → `Ballistics` → `Environment` → `Weapons` → `Health` → `Audio` → `AI` → `Mission` → `Character` → `UI`.
3. Üretilen asset'leri (`Content/EGE/` altında: lens ve cam materyali, 29 ses, iki harita) commit et; Git LFS'e kendiliğinden girerler.
4. Her fazın raporundaki varsayım listesini doğrula ve `Docs/Faz<N>-Denetim-Notlari.md` dosyalarını yaz.
5. `Bootstrap.ps1` sıfır döndüyse `Tools\PublishRelease.ps1 -Version v0.1.0` ile paketle ve yayınla; indirme bağlantısını proje sahibine ilet.

Bir adım takılırsa sonrakine geçme; nerede ve neden takıldığını `Docs/Yerel-Rapor.md` ile birlikte gönder.

## Her oturumda yapılacaklar

```powershell
git pull --rebase
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\Bootstrap.ps1
```

`Bootstrap.ps1` ön koşulları winget ile kurar, editör hedefini derler, kodla üretilen asset'leri (lens ve cam materyali, yer tutucu sesler, geliştirme ve görev haritası) üretir ya da üretici betikler değiştiyse günceller, oyunu arayüzsüz çalıştırıp doğrular ve `Docs/Yerel-Rapor.md` dosyasını yazar. Çıkış koduna göre:

| Kod | Anlamı | Yapılacak |
|---|---|---|
| `0` | Derlendi ve doğrulandı | Raporu commit edip gönder. Yayın istendiyse "Paketleme ve yayın" bölümüne geç. |
| `1` | Bir adım başarısız | Aşağıdaki "Hata düzeltme" kurallarıyla düzelt, betiği yeniden çalıştır. Sıfır olana kadar tekrarla. |
| `2` | Yalnızca insan adımı bekleniyor | Betiğin sonunda listelenen adımı proje sahibine **tek cümleyle** söyle. Raporu commit edip gönder. |

Her çalıştırmadan sonra:

```powershell
git add -A
git commit -m "Yerel: <ne yapıldı>"
git pull --rebase
git push
```

## Hata düzeltme

Derleme çıktısı `Saved\EGE\build-editor.log` dosyasındadır; ilk hatalar `Docs/Yerel-Rapor.md` içinde de durur.

1. Yalnızca hatayı düzelt. Yeniden yapılandırma, yeniden adlandırma, yeni soyutlama, yeni modül ya da eklenti bağımlılığı ekleme. Mimari `Docs/Mimari.md` içinde tanımlı.
2. Bir include eksikse doğru başlığı ekle; bir API imzası farklıysa çağrıyı kurulu motor sürümündeki gerçek imzaya uyarla.
3. `Config/DefaultEngine.ini` içindeki yüzey ya da kanal listesini değiştirirsen `Source/EGEBodycam/Core/EGECollision.h` ve `Core/EGEProjectValidation.cpp` içindeki tabloları da aynı şekilde değiştir.
4. `// TODO`, boş gövde, yorum satırına alınmış kod bırakma. Sihirli sayı ekleme; ayarlanabilir değerler `UPROPERTY` ya da `UDeveloperSettings` üzerinden açılır.
5. Bir betik (`Tools\*.ps1`, `Tools\Editor\*.py`) hatalıysa betiği düzelt; adımı elle yapıp geçme.
6. Yaptığın her düzeltmeyi `Docs/Faz1-Denetim-Notlari.md` dosyasına ekle: dosya, eski hali, yeni hali, neden. Sonraki fazlarda dosya adı `Docs/Faz<N>-Denetim-Notlari.md` olur.

## Faz denetimi

Her fazın raporunda (`Docs/Faz<N>-Rapor.md`) gerçek motorla doğrulanması gereken, harfle numaralanmış bir varsayım listesi var (Faz 1: A-D, Faz 2: E-H, Faz 3: I-K, Faz 4: L-N, Faz 5: O-P, Faz 6: Q-S, Faz 7: T-V; toplam 215 madde, dökümü `Docs/Durum-Ozeti.md` içinde). Hepsini kurulu motorla doğrula ve sonucu `Docs/Faz<N>-Denetim-Notlari.md` dosyasına tek satırla yaz: `A1 — doğrulandı` ya da `A1 — düzeltildi: <ne>`.

Çalışma anı ve görsel maddeler için Faz 1 ve 2'de `Docs/Faz<N>-Kurulum.md` dosyasındaki doğrulama listesini, Faz 3'ten itibaren raporun "Çalışma anı" tablosunu kullan.

Çalışma anı maddeleri oyunun gerçekten çalıştırılmasını gerektirir. Oyunu açıp sınayamıyorsan o maddeleri "sınanmadı" diye yaz; doğrulanmış gibi işaretleme. Yardımcı konsol komutları: `ege.Hurt <bölge> <hasar>` (oyuncuyu yaralar), `ege.Quality <0-3>` (grafik kalitesi), `show Navigation` (NavMesh); mermi yollarını çizmek için Project Settings → Game → EGE Ballistics → Debug Draw.

`L_Dev_Sandbox`, `L_Depot` ve diğer üretilen içerik `Tools\Editor\*.py` betikleriyle kurulur. Betikler ekleyicidir: var olan aktöre dokunmaz, eksik olanı ekler. Bir aktör yanlış üretildiyse betiği düzelt, aktörü haritadan sil ve `Bootstrap.ps1`'i yeniden çalıştır.

## Paketleme ve yayın

Yalnızca `Bootstrap.ps1` sıfır döndükten sonra:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\PublishRelease.ps1 -Version v0.1.0
```

Betik sürüm numarasını yazar, commit atar, gönderir, gerekirse `Tools\BuildAndPackage.ps1` ile paketler ve dosyaları GitHub Releases'a yükler. Sonunda yazdığı **İndirme** bağlantısını proje sahibine ilet.

Sürüm numaraları: ilk oynanabilir sürüm `v0.1.0`; sonraki düzeltmeler `v0.1.1`, `v0.1.2` ... Var olan bir sürüm numarasını yeniden kullanma.

Yayın notuna şunu açıkça yaz: gri kutu harita ve yer tutucu sesler içeren bir geliştirme sürümüdür; hangi varsayımların çalışma anında sınanmadığını belirt.

## Asla

- Zorla push (`--force`) yapma; var olan bir etiketi taşıma.
- `.gitignore` ve `.gitattributes` kurallarını gevşetme.
- `Content/EGE/` dışındaki asset'leri (Fab, Megascans, Launcher paketleri) commit etme: depo herkese açık ve bu paketlerin lisansı ham dosyaların yeniden dağıtımına izin vermez.
- Proje sahibi adına parola, kod ya da lisans onayı girme.
- `Docs/Yerel-Rapor.md` dosyasını elle düzenleme; onu `Bootstrap.ps1` üretir.

## İnsan adımları

Bunlar dışında proje sahibinden bir şey isteme:

1. **Unreal Engine kurulumu:** Epic Games Launcher → Unreal Engine → Library → `+` → `.uproject` içindeki `EngineAssociation` sürümü → Install (yalnızca Core Components). Epic hesabı girişi ve lisans onayı gerektirir.
2. **GitHub oturumu:** `gh auth login` (GitHub.com → HTTPS → tarayıcıyla giriş).
3. **Windows izin penceresi (UAC):** winget bir kurulum için izin isterse "Evet".
4. **Fab'dan asset ekleme:** editördeki Fab penceresinde Epic hesabıyla giriş ve "Add to Project". Hangi asset'lerin gerektiği `Docs/Asset-Listesi.md` içinde, kaydı `Tools/ExternalAssets.manifest.json` içinde tutulur.
