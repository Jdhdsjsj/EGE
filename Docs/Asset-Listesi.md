# Ücretsiz asset arama listesi

"Terk Edilmiş Liman Deposu ve İdari Bina" haritası için. Hepsi ücretsiz kaynaklardan; bütçe sıfır varsayıldı.

## Önce bilmen gerekenler

- **Megascans kütüphanesinin tamamı artık ücretsiz.** Quixel bunu 5 Kasım 2026'da duyurdu; Fab'daki listeler 12 Kasım'a kadar ücretsize çevrildi. Yaklaşık 23.000 taranmış asset, bir Epic hesabıyla alınabiliyor.
- **Nereden alınır:** editörde **Window → Fab** (ya da Content Drawer'daki Fab düğmesi). Arama terimini yaz, sonuçlardan yayıncısı **Quixel Megascans** olanı seç, **Add to Project**.
- **Kalite kademesi:** Megascans için indirme kalitesi seçilebiliyor. 6-8 GB VRAM'li bir kartta dekor ve küçük nesneler için **Medium**, oyuncunun burnunun dibine gelen yüzeyler (zemin, kapı, duvar) için **High** yeterli. En yüksek kademe hem diski hem VRAM'i gereksiz doldurur.
- **Ücretsiz süzgeci:** Megascans dışındaki paketlerde Fab'ın süzgeç menüsünden **Price → Free** seç.
- **Lisans ve repo:** Fab Standard License, asset'leri tek başına (ham dosya olarak) yeniden dağıtmayı yasaklar; yalnızca paketlenmiş oyunun içinde dağıtabilirsin. `EGE` deposu herkese açık olduğu için bu paketler repoya **girmez** (`.gitignore` engeller). Eklediğin her paketi `Tools/ExternalAssets.manifest.json` dosyasına yaz.
- **CC BY lisanslı modeller:** Fab'daki bazı ücretsiz modeller CC BY ile gelir; oyunun jeneriğinde yapımcının adını anmak zorunludur. Manifestteki `license` alanına yaz ki Faz 8'de jenerik listesi çıkarılabilsin.

Aşağıdaki tablolardaki ifadeler **arama terimleridir**, tek tek doğrulanmış liste adları değil: Megascans asset adları genellikle bu kadar sade olur (`Concrete Barrier`, `Wooden Pallet`), ama her terimin kaç sonuç verdiğini Fab'da kendin göreceksin. Aynı şey için birkaç varyasyon al; tek bir bariyerin on kopyası fotogerçekçiliği hemen bozar.

---

## 1. Megascans — yüzeyler (Surfaces)

Tileable PBR materyaller. Greybox duvar ve zeminlerine uygulanır.

| Arama terimi | Nerede kullanılır |
|---|---|
| `concrete floor` · `damaged concrete` · `stained concrete` | Depo zemini, bodrum |
| `concrete wall` · `painted concrete` · `concrete panel` | Depo ve bodrum duvarları |
| `cracked asphalt` · `wet asphalt` · `patched asphalt` | Açık avlu zemini |
| `corrugated metal` · `rusty metal sheet` · `painted metal` | Depo dış cephesi, çatı, sürgülü kapı |
| `metal grating` · `diamond plate` | Paslı ızgara yürüme yolları, merdiven basamakları |
| `brick wall` · `old brick` | İdari bina dış cephesi, bodrum |
| `plaster wall` · `peeling paint` · `damaged plaster` | Ofis koridorları |
| `ceramic tile` · `dirty tiles` | Tuvalet, soyunma odası |
| `linoleum` · `vinyl floor` · `office carpet` | Ofis zeminleri |
| `ceiling tile` | Asma tavan |
| `wood planks` · `plywood` · `old wood` | Palet, sandık, kapatılmış pencereler |
| `gravel` · `mud` · `wet soil` | Avlu kenarları, su birikintisi çevresi |

## 2. Megascans — 3B nesneler (3D)

| Arama terimi | Nerede kullanılır |
|---|---|
| `concrete barrier` · `jersey barrier` | Avluda siper |
| `wooden pallet` · `pallet stack` | Depo içi siper ve dolgu |
| `wooden crate` · `cardboard box` | Raf ve köşe dolgusu |
| `oil drum` · `metal barrel` · `plastic barrel` | Siper, avlu dekoru |
| `tire` · `tire pile` | Avlu, depo köşeleri |
| `rubble` · `debris pile` · `concrete debris` · `brick debris` | Enkaz, yıkık duvar dipleri |
| `metal pipe` · `rebar` · `scrap metal` | Bodrum, hurda yığınları |
| `cinder block` · `concrete block` | Alçak siperler |
| `traffic cone` · `road barrier` | Avlu girişi |
| `trash bag` · `garbage` · `trash pile` | Koridor ve merdiven altları |
| `wooden plank` · `broken wood` · `wood debris` | Ahşap enkaz (ayak sesi yüzeyi) |
| `rope` · `chain` · `tarp` | Liman havası |
| `rock` · `small stones` | Avlu zemin dağınıklığı |

## 3. Megascans — decal'lar

Fotogerçekçiliğin en ucuz kaynağı: düz greybox yüzeyi kırar, tekrarı gizler.

| Arama terimi | Nerede kullanılır |
|---|---|
| `leakage` · `water stain` · `drip` | Duvarlardan aşağı sızıntı izleri |
| `rust stain` · `rust drip` | Metal bağlantı altları, borular |
| `concrete crack` · `wall crack` · `damage` | Duvar ve zemin çatlakları |
| `oil stain` · `grease` | Forklift yolları, araç park yerleri |
| `puddle` · `wet` | Avlu ve bodrumda su birikintileri |
| `dirt` · `grime` · `mud splatter` | Duvar dipleri, kapı eşikleri |
| `moss` · `mold` | Bodrum, kuzey cephe |
| `graffiti` | Terk edilmişlik hissi |
| `tire mark` · `skid mark` | Avlu ve depo zemini |
| `manhole` · `drain` | Avlu drenajı |
| `broken glass` · `glass shards` | Pencere altları (ayak sesi yüzeyi) |
| `road marking` · `painted line` | Depo zemini şerit ve uyarı çizgileri |

## 4. Megascans — bitkiler ve kusurlar

| Arama terimi | Tür | Nerede kullanılır |
|---|---|---|
| `weed` · `wild grass` · `dry grass` | Plants | Asfalt çatlaklarından çıkan otlar |
| `ivy` · `moss` | Plants | Dış cephede sarmaşık |
| `fingerprint` · `smudge` | Imperfections | **Faz 2:** bodycam lensindeki parmak izi ve leke |
| `scratches` · `dust` | Imperfections | **Faz 2:** lens çizikleri; cam ve metal yüzeylerde pürüzlülük kırılması |
| `water drops` · `rain` | Imperfections | **Faz 2:** yağmurda lense düşen damlalar |

Megaplants adlı ayrı ve ücretsiz bir prosedürel bitki kütüphanesi de var (UE 5.7 ve üstü); bu harita için gerekmez.

---

## 5. Epic'in ücretsiz örnek projeleri

Hepsi Fab'da *Epic Games* yayıncısıyla ve ücretsiz. Launcher → Unreal Engine → Library → **Fab Library** altında görünürler. Bunlar tam proje olduğu için içlerinden gerekeni kendi projene **Migrate** ile taşırsın (asset'e sağ tık → Asset Actions → Migrate).

| Paket | İçinden ne alınır | Faz |
|---|---|---|
| **Game Animation Sample** | Yürüme, koşma, durma, dönme animasyon seti ve hareket eşleme (motion matching) kurulumu. Göğüs kamerasından görünen gövde ve bacaklar için. | 3 |
| **Lyra Starter Game** | UE5 mankenleri (MetaHuman ile aynı iskelet), tabanca/tüfek/pompalı ve bunların animasyonları, MetaSound silah sesi örnekleri. Silahlar stilize; yer tutucu olarak iş görür. | 3-4, 6 |
| **MetaHumans** | Şüpheli, rehine ve operatör için gerçekçi yüz ve vücut. | 6-7 |
| **Niagara Examples Pack** | Parçacık sistemi örnekleri; namlu alevi, toz, kıvılcım için başlangıç noktası. | 4 |
| **City Sample** | Sokak nesneleri ve araçlar. Çok büyük bir indirme; yalnızca avlu dekoru eksik kalırsa. | 7 |
| **Content Examples** | Materyal, ışık, post-process, ses örnek haritaları. Öğrenme amaçlı. | — |

---

## 6. Fab'da ücretsiz süzgeciyle aranacaklar

Megascans taranmış yüzey ve nesne kütüphanesidir; silah, karakter ve taktik teçhizat içermez, mobilya ve araç tarafı da zayıftır. Bunlar için **Price → Free** süzgeciyle ara. Liste adlarını burada tek tek saymıyorum: üçüncü taraf listelerin fiyatı ve erişilebilirliği sık değişiyor ve hiçbirini bugün doğrulayamadım.

| Arama terimi | Seçerken nelere bak | Faz |
|---|---|---|
| `pistol` · `glock` · `handgun` | İskeletli (rigged) olmalı: sürgü, şarjör, tetik ayrı kemik. Ayrı şarjör mesh'i şart (şarjör yere düşecek). | 4 |
| `assault rifle` · `AR-15` · `carbine` | Aynı; ayrıca gez-arpacık geometrisi gerçek olmalı (optik hizalama için). | 4 |
| `weapon attachment` · `flashlight` · `laser` · `red dot` | Fener ve lazer modülü, optik. | 4 |
| `tactical gear` · `plate carrier` · `police` · `swat` | Yelek ve teçhizat; MetaHuman ya da UE5 manken iskeletine uyumlu olanlar. | 5-6 |
| `first person arms` · `fps arms` · `gloves` | Göğüs kamerasında sürekli görünen kollar ve eldivenler. | 4 |
| `shipping container` · `forklift` · `pallet jack` | Liman deposunun imza nesneleri. | 7 |
| `office desk` · `office chair` · `filing cabinet` · `cubicle` | İdari bina. | 7 |
| `industrial door` · `metal door` · `roller door` | Kapı sistemi için ayrı kanat + kasa mesh'i gerekir. | 3 |
| `electrical panel` · `fuse box` · `breaker` | Ana elektrik panosu. | 7 |
| `fluorescent light` · `industrial lamp` · `light bulb` | Vurulup söndürülebilen ışık kaynakları. | 7 |
| `muzzle flash` · `bullet impact` · `blood vfx` | Niagara efektleri. | 4-5 |
| `chain link fence` · `barbed wire` | Avlu çevresi. | 7 |

Fab ayrıca iki haftada bir değişen "Limited-Time Free" paketler yayınlıyor. Proje sürerken her dönem bak; endüstriyel ortam ve silah paketleri sık çıkar ve bir kez alınan paket kütüphanende kalır.

---

## 7. Fab dışı ücretsiz kaynaklar

HDRI gökyüzü ve ses için Megascans'e güvenme. Aşağıdakiler `Content/External/` altına içe aktarılır. İndirmeden önce her dosyanın lisansını kendi sayfasında kontrol et.

| Kaynak | Lisans | Ne için |
|---|---|---|
| **Poly Haven** | CC0 | HDRI gökyüzü: `overcast`, `cloudy`, `rainy` ara. Kapalı, gri gün ışığının temeli. Ayrıca doku ve modeller. |
| **ambientCG** | CC0 | Megascans'te bulamadığın tileable yüzeyler. |
| **Freesound** | Dosyaya göre değişir (CC0, CC BY, CC BY-NC) | Kapı gıcırtısı, kovan sesi, telsiz cızırtısı, yağmur. CC BY-NC olanları **alma**; oyunu dağıtacaksın. |
| **Sonniss GameAudioGDC** | Telifsiz (yıllık ücretsiz paketler) | Silah sesleri, ayak sesleri, ortam. Büyük arşivler; yalnızca gerekeni içe aktar. |

Silah sesi konusunda dürüst olmak gerekirse: ücretsiz kaynaklardaki kayıtlar oyunun "%50'si ses" hedefinin en zayıf halkası olacak. Faz 6'da tek bir kaydı MetaSounds içinde katmanlara ayırıp (mekanik, patlama, kuyruk) mekâna göre yeniden birleştirerek bunun büyük kısmını kapatacağız.

---

## 8. Faz 1 için en küçük alışveriş listesi

Şimdi yalnızca akışı sınamak için üç şey yeterli; kalanını ilgili fazda alırsın:

1. Megascans'ten bir 3B nesne (`concrete barrier`) → Nanite ve harici içerik akışı testi.
2. Megascans'ten bir yüzey (`concrete floor`) → zemine uygula, Lumen yansımasını gör.
3. Megascans'ten bir decal (`leakage`) → bir duvara yapıştır.

---

## Kaynaklar

- Megascans'in ücretsiz olması (Quixel duyurusu): https://quixel.com/news/update-megascans-are-going-free-again
- Aynı haberin ayrıntıları: https://cgchannel.com/2026/11/epic-has-made-megascans-free-again-for-good-this-time
- Megaplants: https://digitalproduction.com/2026/11/13/quixel-megascans-free-again
- Fab'da ücretsiz içerik ve Price → Free süzgeci: https://dev.epicgames.com/documentation/unreal-engine/free-epic-games-content-for-unreal-engine
- Epic'in ücretsiz örnek projeleri (Fab kategorisi): https://www.fab.com/category/tutorials-examples
- Lyra Starter Game: https://dev.epicgames.com/documentation/unreal-engine/lyra-sample-game-in-unreal-engine
- Fab indirme ayarları ve Megascans kalite kademesi: https://dev.epicgames.com/documentation/fab/exporting-assets-from-fab-in-launcher
- Fab Standard License: https://www.fab.com/cla
- Limited-Time Free içerik: https://www.unrealengine.com/fabfreecontent
