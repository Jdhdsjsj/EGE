# Faz 2 — Gövde kamerası

Bu fazda eklenenler: geniş açılı fıçı distorsiyonlu lens, gecikmeli otomatik pozlama, düşük ışıkta artan sensör kumu, adım/nefes/darbe kaynaklı prosedürel sarsıntı ve sağ üst köşedeki REC damgası.

> Bu kod da Unreal Engine ile derlenmedi. Varsayımlar ve denetim listesi: [Faz2-Rapor.md](Faz2-Rapor.md).

## Kendiliğinden olanlar

`Tools\Bootstrap.ps1` çalıştığında:

1. Kod derlenir.
2. `Tools\Editor\build_content.py` editörü arayüzsüz açar ve eksikse şunları üretir:
   - `Content/EGE/Camera/M_BodycamLens` — lens post-process materyali
   - `Content/EGE/Maps/Dev/L_Dev_Sandbox` — test haritası (içinde penceresiz karanlık bir oda var)
3. Oyun başladığında karakterin kamerası kendiliğinden gövde kamerasına dönüşür; ek bir editör adımı gerekmez.

Lens materyali üretilemezse oyun yine çalışır: renk sapması, vinyet ve kum motorun yerleşik ayarlarına düşer, yalnızca fıçı distorsiyonu olmaz. Output Log'da `[Bodycam] Lens material ... not found` uyarısı çıkar.

## Gövde mesh'i (isteğe bağlı, asset gerektirir)

Aşağı bakınca kendi gövdeni, kollarını ve bacaklarını görmek için bir iskelet mesh gerekir. Repoda mesh yok; Fab'dan bir karakter paketi eklendikten sonra (bkz. `Asset-Listesi.md`, bölüm 5 ve 6):

1. **Project Settings → Game → EGE Bodycam → Body → Body Mesh**: mesh'i seç. İstersen *Body Anim Class* ile Animation Blueprint'ini de ver.
2. Mesh zemine oturmuyorsa ya da yana bakıyorsa *Body Mesh Location / Rotation* değerlerini düzelt (standart manken için varsayılanlar doğrudur).
3. Kamera kendiliğinden `spine_05` kemiğine bağlanır. Yerini tam ayarlamak için mesh'in **Skeleton** editöründe göğüs kemiğine sağ tıkla → **Add Socket**, adını `bodycam_socket` yap ve yeleğin önüne, göğüs hizasına taşı. Soket varsa kemik yedeği kullanılmaz.

Bu ayarlar `Config/DefaultGame.ini` içine metin olarak yazılır; Blueprint gerekmez.

## Ayarlar nerede

| Ne | Nerede |
|---|---|
| Görüş açısı, lens (distorsiyon, renk sapması, keskinlik, vinyet, kum), pozlama | Karakterdeki **Bodycam** bileşeni (`UEGEBodycamComponent`) |
| Adım salınımı, nefes, titreşim, iniş ve şok darbeleri, yay sertlikleri | Karakterdeki **CameraMotion** bileşeni (`UEGECameraMotionComponent`) |
| Damga metinleri (UNIT, CAM), saat dilimi, pil, yazı boyutu ve renkleri | Project Settings → Game → **EGE Bodycam** → Overlay |
| Lens materyali ve gövde mesh'i yolları | Project Settings → Game → **EGE Bodycam** |
| Yakın kırpma düzlemi (3 cm) | `Config/DefaultEngine.ini` → `NearClipPlane` |

Bileşen değerlerini kalıcı değiştirmek için `AEGECharacter`'dan bir Blueprint türetmek gerekmez: C++ başlıklarındaki varsayılanlar projenin varsayılanıdır. Denemek için Play sırasında karakteri seçip Details panelinden değiştir; beğendiğin değeri başlığa yaz.

Lens parametreleri üç yerde aynı olmalıdır: `Camera/EGEBodycamComponent.h` (varsayılanlar), `Tools/Editor/build_lens_material.py` (materyal parametreleri) ve `Shaders/EGEBodycamLens.ush` (paketleme sırası).

## Doğrulama listesi

`L_Dev_Sandbox` haritasında Play'e bas.

**Lens**
- [ ] Ekran kenarlarına yakın düz çizgiler (duvar köşeleri, kapı kasası) dışa doğru bombeli görünüyor; merkez düz.
- [ ] Köşelerde parlak-karanlık sınırlarında ince kırmızı/mavi saçak var; merkezde yok.
- [ ] Köşeler hafifçe kararıyor.
- [ ] Karanlık odaya girince görüntü kumlanıyor; dışarıda kum neredeyse görünmüyor.

**Pozlama**
- [ ] Karanlık odadan kapıya dönünce dışarısı kısa bir an patlıyor, yarım saniye civarında oturuyor.
- [ ] Dışarıdan karanlık odaya girince içerisi önce simsiyah, sonra yavaşça seçilir oluyor; uyum çıkıştakinden yavaş.

**Sarsıntı**
- [ ] Yürürken kamera adım temposuyla hafifçe yana yatıyor ve aşağı-yukarı oynuyor; durunca oturuyor.
- [ ] Dururken çok hafif bir nefes salınımı var.
- [ ] Bir kutunun üstünden atlayınca inişte kamera aşağı vurup geri geliyor.
- [ ] Hızlı yürürken her ayak basışında kameranın hafifçe aşağı vurduğu hissediliyor.

**Damga**
- [ ] Sağ üstte dört satır: `REC` + `BAT 87%`, tarih-saat ve `+0300`, `UNIT: TACT-04`, `AXON-SIM CAM 02`.
- [ ] REC'in yanındaki nokta saniyede bir yanıp sönüyor; saat her saniye ilerliyor.
- [ ] Ekranda nişangâh, can barı, mermi sayacı, minimap **yok**.

**Log** (Output Log, `LogEGE`)
- [ ] `[Bodycam] Lens material applied: M_BodycamLens`
- [ ] `[Bodycam] Overlay added to viewport.`
- [ ] Gövde mesh'i atanmadıysa: `[Bodycam] No body mesh assigned; camera stays at its capsule offset.`
