# Kül Hattı • Kıyı Operasyonu

Unreal Engine 5.6 ve Blender 4.3.2 için mobil hayatta kalma prototipi. V7 ayrı bir yerel C++ projesidir. V6 web sürümünün dosyaları, iOS paketi ve Android paketi olduğu gibi kalır.

## Neler çalıştırıldı?

Blender'da sahneler açıldı. C++ maç kuralları, ağ paketi yazma ve okuma, karakter duruşları, eşya toplama, atış, araç kullanımı ve iki tam bot maçı Linux'ta test edildi. Unreal Editor, UnrealBuildTool ve telefon derlemeleri bu ortamda çalıştırılmadı. Cihazda açılış, jiroskop yönleri, dokunma, bağlantı ve kare hızı hâlâ test gerektiriyor. Bu dal IPA veya APK içermez.

## İçerik

| Bölge | Arazi | Üst süre | Yerleşim |
| --- | --- | --- | --- |
| Kuzey Kıyısı | 4 × 4 km | 30 dk | 9 bölge, 338 sandık noktası |
| Taşlı Koy | 2 × 2 km | 15 dk | 7 bölge, 259 sandık noktası |

Maç 30 saniyelik hazırlıktan sonra uçuşa geçer. Kalan yerleri botlar doldurur. Tek ekip kalınca süre dolmadan da maç biter. Uçuş sırasında haritayı açıp iniş yerini işaretle. Atladıktan sonra paraşütü elle veya otomatik aç. Evlerdeki sandıklara yaklaşıp **Al** düğmesine bas. Dürbünleri çantadan tak. Silahsızken yakın dövüş yapılabilir.

- Dört kıyafet, dokuz silah, 3×, 4×, 6× ve 8× dürbünler. Silahlar M416, AKM, SCAR-L, M249, AWM, M24, P92, Sahil 9 ve Tufan 12.
- Enduro motosiklet, sedan, arazi aracı, zırhlı, sürat botu, paletli araç, nakliye uçağı ve paraşüt.
- Haritada takım işaretleri, kısa süreli adım ve atış yönleri var. Rakiplerin canı gösterilmez. Kamera, jiroskop, ses, ekip ve harita tarafı ayarlardan değişir.
- Karakterler ayrı eklem parçalarıyla hareket eder. PBR yüzeyler ve ışıklar Blender sahnesindedir. Unreal sürümünde renkli köşeler ve çalışma anında oluşturulan geometri kullanılır. İki ortamın görüntüsü farklı olabilir.

## Açılış ve derleme

1. Unreal 5.6 C++ araçlarıyla BattleRoyale.uproject dosyasını açıp editör modülünü derle. Editörün Python eklentisi ilk açılışta Content/Python/init_unreal.py ile /Game/KH/M_Field malzemesini oluşturur. Çalıştırmadan önce malzemenin kaydedildiğini doğrula.
2. Başlangıç haritası /Engine/Maps/Entry. Play ile lobi açılır. BRGameMode, BRMobileController ve BRField sahneyi kodla kurar. Önceki sürümdeki GeneratePrototypeMap.py betiği bu akışta kullanılmaz.
3. Mac veya Linux'ta UE_ROOT kurulu motorun Engine klasörünü içeren dizindir. Editörü hazırlamak için `bash Scripts/Prepare.sh` çalıştırılır. Mobil derleme betikleri bu adımı içerir.
4. iOS için Mac üzerinde Xcode, proje kimliği, Apple geliştirme takımı, sertifika ve uygun profil ayarlandıktan sonra `bash Scripts/BuildIOS.sh` kullanılır. Android için Unreal mobil araçları ve SDK/NDK kurulumu ardından `bash Scripts/BuildAndroid.sh` kullanılır. Çıktı hedefi Artifacts klasörüdür. Depodaki önceki Codemagic yapılandırması bu oyunun derlemesini doğrulamaz.

## Aynı ağda test

Ev sahibi **Oda aç** seçeneğini kullanır. Diğer cihazlar **IP ile bağlan** bölümüne ev sahibinin yerel IPv4 adresini girer. Oyun bağlantısı 7777 numaralı UDP portunu kullanır. Aynı ekip numarasıyla en fazla dört kişi oynar. Haritayı ilk başlatan belirler. Diğerleri hazırlık süresi içinde **Başla** düğmesine basar. İlk cihaz ayrılırsa oda kapanır. Oda listesi, çevrim içi arkadaş hesapları, sesli sohbet, kalıcı mesajlar, genel eşleştirme ve barındırılan sunucu henüz yok. Yüz gerçek cihazla yük testi yapılmadı.

Masaüstünde WASD ile hareket et. Kamerayı fareyle sürükle. F ateş, sağ tık nişan, E topla, R doldur, boşluk zıpla veya atla, C eğil, Z yat, V bin veya in, Tab harita, I çanta. Dokunmatik düğmeler fareyle de kullanılabilir.

## Blender ve testler

Art/Kul-Hatti-V7-Atolye.blend dosyasındaki sahne listesinden 01 • Liman, Kuzey Kıyısı ve Taşlı Koy'a geçilebilir. Harita sahneleri düzenlenebilir yerleşim önizlemeleridir. Oyun için yerleşim kaynağı KHSim.h dosyasıdır. Blender'daki elle taşınan nesneler otomatik olarak oyuna aktarılmaz.

- `bash Scripts/Check.sh` C++17 ve Python 3 ile paket ve maç testlerini çalıştırır.
- `bash Scripts/BuildArt.sh` C++17 ve Blender ile kaynak tariflerinden model paketini ve üç sahneyi yeniden oluşturur. Atölye dosyasının üzerine yazacağı için el ile yapılan değişiklikler ayrı kaydedilmelidir.
- Content/Field/Kit.khm içindeki 60 modelin adları ve boyutları Design/Geometry.json içinde. Toplam 106.544 üçgen, sahnede tekrarlanan nesneler hariç.
- KHWire.h her kullanıcıya kendi envanterini iletir. Diğer oyuncuların canı, envanteri ve uzaktaki rakip konumları pakete eklenmez. Deneysel bağlantı katmanında gecikme telafisi ve hile koruması tamamlanmadı.

Önceki tasarım belgeleri ve BRCharacter sınıfı geçmiş çalışma için korunur. V7 oynanış kurallarının kaynağı KHSim.h dosyasıdır.
