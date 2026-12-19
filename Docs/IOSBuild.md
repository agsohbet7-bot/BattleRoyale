# Northshore iOS denemesi

`northshore-device` adlı ayrı Codemagic iş akışı elle başlatılır. Önceki `unreal-ios` işlemi sadece Mac editörünü derler. Yeni akış 120 dakika üst sınırla M2 üzerinde Xcode 16.2 kullanır. Hesabın ücretsiz dakika bakiyesi bu ayardan bağımsızdır. Akışta mağaza yüklemesi veya ücretli plana geçiş yoktur.

## Girdiler

- Epic kaynaklarını okuma yetkili, süresi geçmemiş `UE_GITHUB_TOKEN` değişkeni Codemagic'in `unreal` grubunda gizli tutulmalı. Değerini loglara veya depoya eklemeyin. Yalnızca denetlediğiniz dalı kullanın. Gereksiz yetkileri ve deneme bitince erişimi kaldırın.
- Yeni iş akışı önce testleri çalıştırır. Ardından 5.6 kaynaklarını temiz dizine indirir, Mac ve iOS bağımlılıklarını hazırlar. Derleme süresi ve disk tüketimi makinenin sınırını aşabilir. Önceki çalışmanın 82 GB'lık dizinini önbellekten geri yükleyebildiği varsayılmaz.
- `Scripts/PrepareNorthshore.sh` ShaderCompileWorker ve BattleRoyaleEditor hedeflerini derler. Editörde `Scripts/BuildNorthshore.py` 134 mesh, renk malzemesi, sesler, yerleşimler ve oynanış aktörlerini üretir. Editör yazılan dosyaları kontrol edince `Saved/Northshore.ready` oluşur. Mevcut harita ya da materyal varsa işlem dosyaları ezmeden durur. Yeni üretim için temiz bir çalışma kopyası kullanın.
- `Scripts/BuildUnsignedIOS.sh` iPhoneOS için UAT ile Development derlemesini dener. Xcode'a imzalama yapmaması için geçici ayar verir. Unreal sürümünün profil veya takım gereksinimi bu aşamada süreci durdurabilir.
- `Scripts/CollectIOS.py` yeni üretilmiş, beklenen kimliğe sahip, oyun verileri bulunan imzasız ARM64 iOS uygulaması arar. İmza, profil, eksik dosya, simülatör veya eski çıktı durumunda paketi reddeder. Kontroller başarılı olursa çıktı `Artifacts/BattleRoyale-Unsigned.ipa` olur.

Bu sürecin Mac aşamaları henüz uçtan uca denenmedi. Çıktının iOS cihazında kurulabilmesi için cihazla uyumlu imzalama ve kurulum süreci gerekir. Ayrı bir takım ve imzalama yapılandırması için önceki `Scripts/BuildIOS.sh` korunmuştur.
