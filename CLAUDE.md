# EGE Bodycam

Bu depoda çalışırken `AGENTS.md` dosyasını uygula: iş bölümünü, oturum sırasını, hata düzeltme kurallarını,
paketleme ve yayın adımlarını ve "Asla" listesini o dosya tanımlar. Güncel durum `Docs/Durum-Ozeti.md` içinde.

## Bu makinedeki görev

Proje sahibi elle komut çalıştırmıyor ve ara onay vermek istemiyor. Windows komutu çalıştırabilen bir oturumdaysan
(yerel Claude Code) aşağıdakini baştan sona, durmadan yap:

1. `git pull --rebase` ile `main` dalını eşitle.
2. `powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\Bootstrap.ps1` çalıştır: eksik ön koşulları kurar,
   `EGEBodycamEditor Win64 Development` hedefini derler, içerik betiklerini ve arayüzsüz doğrulamayı çalıştırır.
3. Derleme ya da betik hatası çıkarsa kök nedenini düzelt ve yeniden çalıştır; çıkış kodu 0 olana kadar sürdür.
   36 `.cpp` dosyasının hiçbiri gerçek Unreal başlıklarına karşı derlenmedi: hata çıkması beklenir.
   Bağımlılık sırası ve Unreal Engine 5.9 notları `AGENTS.md` içinde.
4. Her düzeltmeyi `Docs/Faz<N>-Denetim-Notlari.md` dosyasına yaz; `Docs/Yerel-Rapor.md` dosyasını `Bootstrap.ps1` üretir.
   Düzeltmeleri ve `Content/EGE/` altında üretilen asset'leri commit edip `main` dalına gönder.
5. `powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\PublishRelease.ps1 -Version v0.1.0 -Build` ile paketle
   ve GitHub Releases'a yükle. Kurulum dosyası 2 GiB sınırını aşarsa `BuildAndPackage.ps1` parçalı kurulum üretir.
6. Bitince proje sahibine tek mesajda indirme bağlantısını, düzeltilen hata sayısını ve son commit'i yaz.

Yalnızca bir hesap girişi, lisans onayı ya da donanım engeli çıkarsa dur ve tam nedenini yaz.

Bu oturum Windows komutu çalıştıramıyorsa (bulut ortamı) derleme ve paketleme yapılamaz: yalnızca kod, betik ve
belge değişikliği yapıp `main` dalına gönder ve bunu açıkça söyle.
