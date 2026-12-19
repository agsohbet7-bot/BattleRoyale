# İlk oynanış kontrolü

Üretilmiş NS_Island haritasını açın. Birinci denemeyi tek kişi, sonra iki ayrı istemci ile yapın.

| İşlem | Telefonda | Klavyede |
|---|---|---|
| Karakter ve kıyafet | TİP, KIYAFET | 1, 2 |
| Geri sayımı başlat | BAŞLA | Enter |
| Hareket ve bakış | Sol çubuk, boş alanda kaydırma | WASD ve fare |
| Koşma ve zıplama | KOŞ, ZIPLA | Sol Shift, boşluk |
| Çömelme, yatma, sola ve sağa eğilme | EĞİL, YAT, SOL, SAĞ | C, Z, Q, E |
| Ateş ve dürbün | ATEŞ, NİŞAN | Sol ve sağ fare |
| Silah değişimi ve şarjör | SİLAH, DOLDUR | Tab, R |
| Ganimet, araca binme ve inme | AL/BİN, İN | F |
| Sağlık ve enerji | KİT, ENERJİ | H, B |
| Hareketle nişan | JİRO | Cihaz sensörü gerekir |

1. Lobiye dönüldüğünde tip ve kıyafetin korunduğunu denetleyin. MAÇ başlayınca 12 saniye sonra paraşütle inin. İniş bitmeden ateş açılamamalı.
2. Şarjör boşalınca yedekten doldurmayı, ateş hızını, siper arkasından isabeti ve düşman can bilgisinin görünmediğini test edin.
3. Araç sürerken engelleri, iskeleye yanaşmayı ve güvenli inişi deneyin. Araçlar basit yer takibi ve kutu çarpışması kullanır. Denizden çıkış için kıyıya veya iskeleye yaklaşın.
4. Haritada sadece geçici ses işaretlerini kontrol edin. Adım 22 m, atış 160 m sınırı içindedir. Çember 35 saniyeden sonra daralır. Tur sonu lobisine dönüş 9 saniyedir.
5. Aynı ağda bir cihazda KUR ile oturum açın. Diğerinde KATIL ile sunucunun IPv4 adresini yazın. UDP 7777 erişilebilir olmalı. İki kişi de katılınca BAŞLA seçin. Sonradan katılanlar sonraki turu bekler.
6. EKİP ekranında isim veya sayısal ID aranır. +ID yazmak yerel favori işaretini değiştirir. Favoriler isimle saklanır. Eşleşen isimler karışabilir.

## Kapsam

C++ hareket kodu karakteri ayrı gövde ve bacak parçalarıyla hareket ettirir. Blender'da ayrı iskelet ve yürüyüş animasyonları bulunur. Tam vücut hareket yakalama, gelişmiş sürüş fiziği, engelleri dolaşan bot navigasyonu, küresel arkadaş servisi, takım eşleştirme ve kalıcı sunucu hizmeti bu sürümde mevcut değildir. 100 kişi yapılandırma hedefidir. Bu kapasite ölçülmedi.
