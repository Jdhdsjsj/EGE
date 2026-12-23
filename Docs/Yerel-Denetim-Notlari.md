# Yerel denetim notları

Bu belge, kodun gerçek makinede (Windows, Unreal Engine 5.9.0, MSVC 14.44, Windows SDK 10.0.26100.0) ilk kez
derlenip çalıştırılması sırasında bulunan sorunları ve düzeltmelerini kaydeder. `Docs/Yerel-Rapor.md` dosyasını
`Bootstrap.ps1` her çalıştırmada yeniden üretir ve yalnızca son çalıştırmayı gösterir; kalıcı kayıt buradadır.

Tarih: 22–23 Aralık 2026.

## Nasıl çalıştırıldı

Bu oturum bilgisayarda Windows komutu çalıştıramıyor. Betikler, `Saved\` klasörüne konan tek seferlik başlatıcılar
(`Tools/Derle.cmd`, `Tools/Paketle.cmd`, `Tools/Dene.cmd`, `Tools/DenePaket.cmd`) Dosya Gezgini'nde çift tıklanarak
çalıştırıldı; günlükler `Saved\` altından okundu. Her başlatıcı tek bir betiği bir kez çalıştırır.

## Derleme hattı

| # | Belirti | Neden | Düzeltme |
|---|---|---|---|
| 1 | Bootstrap "Unreal Engine 5.9 kurulu değil" dedi. | Motor `C:\Users\<kullanıcı>\Epic Games\UE_5.9` altında; Launcher kaydında ve kayıt defterinde bulunamadı. | `Find-EgeEngineRoot` kullanıcı klasörüne ve sabit sürücülerin köklerine de bakıyor, sürümü `Build.version` ile doğruluyor. `EGE_ENGINE_ROOT` ile elle verilebilir. |
| 2 | UnrealBuildTool: `Could not find NetFxSDK install dir; this will prevent SwarmInterface from installing` (RulesError). | Build Tools kurulumunda .NET Framework SDK yok. | Bkz. aşağıdaki "NETFXSDK" bölümü. |
| 3 | `.NET Framework Developer Pack` kurulumu 7 saatten uzun süre bekledi. | winget kurulumu yönetici onayı istiyor; gözetimsiz çalışmada onay penceresi yanıtsız kalıyor. | Bootstrap bu paketi artık kurmuyor. |
| 4 | İçerik adımı: `Cannot compile material ...: this editor has no renderer`. | UE 5.9, `-nullrhi` altında `MaterialEditingLibrary.recompile_material` çağrısını reddediyor. | `build_lens_material.py` ve `build_materials.py` render yoksa derlemeyi atlayıp grafiği kaydediyor; shader'lar ilk gerçek yüklemede derleniyor. |
| 5 | `gh auth status`: "You are not logged into any GitHub hosts". | Bu Windows kullanıcısında GitHub CLI oturumu yok. | İnsan adımı. Paketleme bunu gerektirmez; yayın gerektirir. |

### NETFXSDK

Editör hedefi `SwarmInterface` modülünün kurallarını yükler ve bu kurallar .NET Framework SDK klasörünün yolunu ister.
Launcher ile kurulan motorda modül derlenmiş geldiği için SDK'nın içeriği kullanılmaz; yalnızca yolun var olması gerekir.
UnrealBuildTool yolu önce `UE_SDKS_ROOT` altındaki AutoSDK düzeninde, sonra kayıt defterinde arar
(`MicrosoftPlatformSDK.TryGetNetFxSdkInstallDir`).

`Enable-EgeNetFxSdkPlaceholder` (Common.ps1), SDK kayıtlı değilse `UE_SDKS_ROOT` değişkenini **yalnızca o süreç için**
`Saved\EGE\AutoSdk` altındaki boş bir düzene yöneltir. Kayıt defterine ve sisteme dokunmaz. Gerçek SDK kurulursa
(`winget install --id Microsoft.DotNet.Framework.DeveloperPack_4 -e`, yönetici onayı ister) yer tutucu devreye girmez.

## Kod

İlk gerçek derlemede UHT hatasız geçti. 36 `.cpp` dosyası tek çeviri birimi (`Module.EGEBodycam.cpp`) olarak derlendi.

| # | Faz | Hata | Düzeltme |
|---|---|---|---|
| 6 | 2, 4, 5, 6 | C2374/C2086: `CmPerMeter` ve `SecondsPerMinute` sekiz dosyanın adsız ad alanında ayrı ayrı tanımlıydı; unity derlemede çakıştı. | `Core/EGEUnits.h` içine taşındı (`EGEUnits::`). |
| 7 | 6, 7 | C2374/C2086: `PlaceholderColorParameter` iki dosyada tanımlıydı. | `EnemyBodyColorParameter` ve `HostageBodyColorParameter`. |
| 8 | 6 | C2665: `UNavigationSystemV1::GetCurrent(const UWorld*)` yok; `ProjectPointToNavigation` da const değil. | `FNavigationSystem::GetCurrent<UNavigationSystemV1>` ve yerel `const_cast` (EGETacticalQuery.cpp). |
| 9 | 6 | C4263/C4264: `AEGEEnemyController::MoveTo`, `AAIController::MoveTo` sanal işlevini gizliyordu. | `NavigateTo` olarak yeniden adlandırıldı. |

Unity derleme için kural: birden çok `.cpp` dosyasının kullandığı sabit ya da yardımcı, adsız ad alanına değil ortak
bir başlığa konur.

## Doğrulananlar

- `EGEBodycamEditor Win64 Development`: `Result: Succeeded`.
- İçerik betikleri: 29 ses, `M_BodycamLens`, `M_Glass`, `L_Dev_Sandbox` (36 aktör), `L_Depot` (185 aktör).
- Arayüzsüz çalışma (`-game -nullrhi`): `[Validation] Project configuration OK (0 problems)`; 20 girdi eylemi;
  görev alt sistemi depo haritasında başladı.
- `BuildCookRun` Win64 Shipping: cook `0 error(s), 0 warning(s)`; kurulum ve portable arşiv üretildi.

## Duman testi ve oynanış

`Tools/SmokeTest.ps1`, oyunu `-EGESmoke=<saniye>` ile başlatır: oyun o kadar çalışır, üç ekran görüntüsü alır, kapanır.

| # | Bulgu | Düzeltme |
|---|---|---|
| 10 | Girdisiz oyuncu her turda ~20 saniyede vuruldu ve görev yeniden başladı. Başlangıç noktası avlu lambasının altında, avlu nöbetçisi 32 m ötede ve oyuncuya dönüktü. | `Enemy_Yard` kapıya sırtı dönük başlıyor (`depot_plan.py`). İkinci testte oyuncu 120 saniye hayatta kaldı. |
| 11 | Plan değişince harita değişmiyordu: üretici yalnızca eksik aktörleri ekliyordu. | `build_depot_map.py`, var olan aktörlerin konum ve dönüşünü plana eşitliyor. |
| 12 | Editör her açılışta `Config/DefaultEngine.ini` dosyasına AndroidFileServer ayar bloğu yazıyordu (çalışma ağacını kirletiyordu). | Eklenti `.uproject` içinde kapatıldı. |

## Karakterler ve çevre (23 Aralık, ikinci tur)

| # | Değişiklik | Durum |
|---|---|---|
| 13 | Düşmanlar ve rehine artık insan figürü: `UEGEMannequinComponent`, motorun manken paketinden (Manny / Quinn) iskeletli gövde yükler; hıza göre tüfek duruşu, yürüyüş, koşu, ölümde ölüm animasyonu oynatır. Paket depoya girmez; `Bootstrap.ps1` onu kurulu motordan `Content/Characters/Mannequins` altına kopyalar. | Yakın görüntüde doğrulandı: figür yüklendi, tüfek duruşunda. |
| 14 | `M_Surface`: doku kullanmayan, dünya uzayında iki ölçekli gürültüyle renk ve pürüzlülük üreten materyal; `AEGESurfaceBlock` yüzey türüne göre parametreleri uygular. Gürültü düğümünün `Position` girişine bağlantı kurulamadığı için ölçek düğümün kendi `Scale` özelliğiyle veriliyor. | Görüntüde doğrulandı: zemin ve duvarlarda leke ve doku var. |
| 15 | Işık renkleri devreye göre (avluda sodyum sarısı, depoda soğuk beyaz, idari binada floresan); konteynerler dört boya renginde; harita üretici var olan aktörlerin özelliklerini her çalıştırmada yeniden uyguluyor. | Betik hatasız çalıştı; renkler ayrıca gözle denetlenmedi. |
| 16 | Her düşman adına göre beş kıyafet renginden birini ve iki gövdeden birini alıyor; rehine turuncu. Yer tutucu silah kutusu elin doğrultusuna çevrildi (ilk görüntüde ele çapraz duruyordu); sac rengi koyulaştırıldı. | **Doğrulanmadı:** derleme ve görüntü testi sürerken bilgisayarla bağlantı kesildi. |

Animasyon grafiği yok: klipler tek tek oynar, aralarında harmanlama ve nişan alma eğimi yoktur. Silah hâlâ bir kutudur.

Görsel denetim için: `Tools\\DeneBak.cmd` (oyuncuyu bir düşmanın karşısına taşır, `Saved\\EGE\\Smoke\\Editor\\smoke_look.png`).
`Tools\\Tur.cmd` derlemeyi ve bu testi sırayla çalıştırır.

## Yayın

Bulut oturumu GitHub Releases oluşturamıyor (oturum türü için yasak) ve bu bilgisayarda GitHub CLI oturumu açık
değil. Yayın için: bir terminalde `gh auth login`, ardından `Tools\Yayinla.cmd`.

## Buluttaki statik denetim

`cxxcheck` (elle yazılmış sahte Unreal başlıklarıyla sözdizimi denetimi) gerçek derleyici varken yetkili değildir ve
yeni motor çağrıları eklendikçe geride kalır. Yetkili olan `Build.bat` çıktısıdır.
