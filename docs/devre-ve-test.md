# Devre bağlantıları ve testler

## ESP32 bağlantıları

| GPIO | Bileşen | Bağlantı |
|---|---|---|
| 4 | DS18B20 | 3,3 V besleme, ortak GND ve veri hattından 3,3 V’a 4,7 kΩ pull-up |
| 19 | Pasif buzzer modülü | Aktif düşük kontrol. Kapak alarmında 2 kHz PWM, varsayılan %15 görev döngüsü. |
| 23 | DHT22 | Ortam sıcaklığı ve bağıl nem |
| 25 | Yeşil LED | Seri akım sınırlama direnci ile |
| 26 | Kırmızı LED | Seri akım sınırlama direnci ile |
| 27 | Kapak butonu | Dahili pull-up, basılıyken GND |
| 32 | BC547 röle sürücüsü | GPIO → 330 Ω → baz, baz → 10 kΩ → GND, emiter → GND, kolektör → alt seviyede etkin röle girişi |

5 V adaptör röle modülünü ve fanı besler. Rölenin COM terminali 5 V’a, NO terminali fanın artı ucuna gider. Fanın eksi ucu adaptör GND’sine bağlanır. ESP32 GND ve adaptör GND sürücü için ortaktır. Kart ve adaptör enerjisi kesikken kablolama yapılır.

### DS18B20’nin bağlı olduğu ilk breadboard

| Hat | Jumper | Sensör deliği |
|---|---|---|
| 3,3 V | 10B → 24F | Kırmızı → 24J |
| GND | 27B → 26F | Siyah → 26J |
| GPIO4 veri | 14D → 28F | Sarı → 28J |

4,7 kΩ direnç ilk breadboard’da 10C (3,3 V) ile 14. sıranın A–E tarafı (GPIO4) arasındadır. Tablodaki renkler kullanılan prob içindir. Farklı bir prob kullanılırsa VDD, GND ve DQ uçlarını ürün bilgisiyle eşleştirin.

## Testler

| Senaryo | Gözlenen sonuç veya durum |
|---|---|
| Donanımda Wi‑Fi ve MQTT/TLS | Adafruit IO bağlantısı ve `cooling-cmd` aboneliği seri çıktıda görüldü. |
| Panelden `ON` ve `OFF` | Fiziksel fan açılıp kapandı. Uygulanan çıkış `cooling-state` feed’ine döndü. |
| Geçersiz komut | Seri monitörde geçersiz komut uyarısı görüldü. Ardından geçerli komut çalıştı. |
| DHT22 ve kapak butonu | Oda sıcaklığı ve nem değerleri seri monitöre yazıldı. Kapak durumu değişimleri görüldü. |
| Kapak 5 saniye açık | Kırmızı LED yandı, buzzer öttü ve fan döndü. |
| Hotspot bağlantısı kurulmadan önce | Bağlantı yeniden denenirken fiziksel DS18B20 ölçümü ve yerel alarm sürdü. Kasıtlı kesinti sonrası MQTT’nin otomatik geri dönmesi ayrıca denenebilir. |
| DS18B20 ile kutu sıcaklığı | Seri Monitör’de 24,44–24,62 °C ölçüldü. Fiziksel ölçüm dashboard’da görüldü. |
| Sıcaklıkla otomatik fan | 28 °C’de açma, 27 °C’de kapatma ve üç fan isteğinin öncelik mantığı bilgisayarda kontrol edildi. Fiziksel eşik geçişi ve %15 PWM’de buzzer sesi son provada doğrulanacak. |
