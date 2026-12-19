# Northshore

Unreal Engine 5.6 ve C++ ile hazırlanan mobil Battle Royale prototipi. Oyunun haritası ve modelleri bu depodaki özgün geometri kaynaklarından üretiliyor. Blender sahneleri ve Unreal aynı ölçüleri, renkleri ve koordinatları kullanıyor.

## İçerik

- 4 × 4 km alanda 64 arazi parçası, yedi yerleşim noktası, 4.103 ağaç, 92 ev, 20 hangar, tarlalar, deniz feneri, köprü ve endüstriyel liman
- İki karakter tipi, dört renk ve ekipman düzeni, sekiz kıyafet kombinasyonu
- AKM, SCAR-L, hafif makineli, pompalı, keskin nişancı tüfeği ve tabanca. Altı farklı şarjör, hasar, menzil ve nişan ayarı
- Yedişer arazi aracı, sedan ve motosiklet, dört bot. Toplam 25 araç ve 162 ganimet
- Sunucuda yönetilen hasar, şarjör, sağlık, tek kişilik araçlar, botlar, paraşüt, daralan alan, eleme ve yeni tur
- Türkçe ekran kontrolleri, hareketle nişan, yerel profil, oturumdaki isim veya ID araması, cihazda saklanan favoriler
- Harita üzerinde kısa süreli ve mesafeye bağlı adım ve atış işaretleri

## Derleme

Temiz bir kopyada [iOS hazırlığı](Docs/IOSBuild.md) ve [kontrol listesi](Docs/MobilePrototype.md) kullanılabilir. Eski küp denemesi ayrı duruyor. Ana harita `/Game/Northshore/Maps/NS_Island` olarak ayarlı. Üretimden önce Content klasörünün boş olması normal.

```bash
bash Tests/check.sh
UE_ROOT="/path/to/UE_5.6" bash Scripts/PrepareNorthshore.sh
UE_ROOT="/path/to/UE_5.6" bash Scripts/BuildUnsignedIOS.sh
```

## Sanat dosyaları

Blender 4.3 ile aynı modelleri, kamera çekimlerini, FBX ve ses çıktılarını tekrar üretmek için aşağıdaki komutlar kullanılabilir. Kamera çekimi için ayrı bir dizin ayırın.

```bash
blender -b --python-exit-code 1 -P Art/showroom.py -- Artifacts/Models
blender -b --python-exit-code 1 -P Art/island_scene.py -- Artifacts/Models
blender -b --python-exit-code 1 -P Tests/verify_blend.py -- Artifacts/Models
blender -b --python-exit-code 1 -P Art/export_fbx.py -- Artifacts/Models
blender -b --python-exit-code 1 -P Art/tour.py -- Artifacts/Camera --tour
```

## Doğrulama sınırı

Blender sahneleri üretildi ve yeniden açıldı. İki karakter, iki ekipman ve bir bina FBX olarak tekrar içe aktarıldı. Kaynak geometrisi, doğma noktaları, ses mesafeleri, şarjör, alan kuralları ve paket ön kontrolleri yerel testlerden geçti. Unreal Editor, iOS paketleme, dokunmatik davranış, jiroskop kalibrasyonu, ağ ve cihaz performansı henüz doğrulanmadı. Blender çekimleri oyun içi kayıt değildir.
