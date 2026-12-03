# Akıllı Soğuk Zincir ve İlaç Gıda Lojistik Takip Ağı

ESP32 tabanlı prototip, kutu sıcaklığını DS18B20 ile ölçüp Adafruit IO’ya gönderir. DHT22 ortam sıcaklığını ve nemini ölçer. Kapak butonu yerel alarmı, dashboard ise röleli fanın uzaktan kontrolünü sağlar. Gerçek donanımda kutu sıcaklığı grafiği, fan kumandası ve kapak alarmı doğrulandı.

## Sistem

- ESP32, DHT22, DS18B20, kapak butonu, yeşil ve kırmızı LED, pasif buzzer, BC547, 5 V röle modülü ve 5 V fan.
- ESP32 USB’den beslenir. Röle ve fan harici 5 V adaptör kullanır. BC547 sürücüsü için iki devre ortak GND kullanır.
- Kapak 5 saniye açık kaldığında kırmızı LED, buzzer ve fan etkinleşir. Buzzer için 2 kHz PWM ve varsayılan %15 görev döngüsü kullanılır.
- Kutu 28 °C’ye ulaşınca sıcaklık kontrolü fanı açar, 27 °C’ye inince bu istek kalkar. Fan, manuel ON komutu, kapak alarmı veya sıcaklık isteğinden biri etkin olduğu sürece çalışır. Buzzer yalnızca kapak alarmına bağlıdır.
- Fan, prototipte soğutma komutunu temsil eder. Gerçek soğuk zincir depolaması aktif soğutma ve sıcaklık doğrulaması gerektirir.

[Ayrıntılı bağlantılar ve test tablosu](docs/devre-ve-test.md)

## Kurulum

1. Arduino IDE’de Espressif Systems **esp32** kart paketini kurun. Kart olarak **ESP32 Dev Module** ve bağlı seri portu seçin.
2. Kütüphane Yöneticisi’nden **DHT sensor library for ESPx** (DHTesp), **PubSubClient**, **OneWire** ve **DallasTemperature** kurun. DS18B20 bu sürümde etkin.
3. `firmware/Akilli_Soguk_Zincir/Akilli_Soguk_Zincir.ino` dosyasını Arduino IDE’de açın. Aynı klasörde `secrets.h.example` dosyasını `secrets.h` adıyla kopyalayıp 2,4 GHz Wi-Fi veya telefon hotspot’u bilgilerini bu yerel dosyaya girin.
4. Kodu yükleyin. Seri Monitör’ü **115200 baud** ve **Yeni satır** ayarıyla açın.
5. Adafruit IO’da aşağıdaki üç feed’i oluşturun. Seri Monitör’e `AIO kullanici_adi AIO_anahtari` biçiminde kendi bilgilerinizi girin. Bu komut Wi-Fi ve doğrulamalı TLS bağlantısını başlatır. Cihaz yeniden başlatıldığında komutu tekrar gönderin.
6. Dashboard’da fan düğmesini `cooling-cmd` feed’ine bağlayın ve açık/kapalı değerlerini tam olarak `ON` ve `OFF` yapın. Fan durum göstergesi için `cooling-state`, kutu sıcaklığı çizgi grafiği için `temperature` seçin.

| Feed | Yön | İçerik |
|---|---|---|
| `cooling-cmd` | Dashboard → ESP32 | Manuel `ON` / `OFF` |
| `cooling-state` | ESP32 → Dashboard | Uygulanan röle çıkışı `ON` / `OFF` |
| `temperature` | ESP32 → Dashboard | DS18B20 etkin ve geçerli okuma alınmışsa kutu sıcaklığı, °C |

DNS adı `io.adafruit.com`, MQTT TLS portu `8883`. Anahtar seri porttan alınır ve RAM’de tutulur. Yerel `secrets.h` dosyası Git tarafından göz ardı edilir. Bağlantı kesilirse ağ görevi yeniden bağlanmayı dener. Yerel kapak ve fan denetimi çalışır. Geçersiz MQTT komutları röle durumunu değiştirmez.

## Doğrulama

Dashboard’dan `ON` ve ardından `OFF` gönderin. Röle ve fanı fiziksel olarak gözleyin ve `cooling-state` değerini karşılaştırın. Kutu sıcaklığı 27 °C veya altındayken manuel isteği `OFF` yapın ve kapak butonunu en az 5 saniye basılı tutun. LED, buzzer ve fan devreye girmeli, butonu bırakınca fan durmalı. DHT22’yi seri çıktıda doğrulayın.

Seri Monitör’de `Kutu:` satırını, Adafruit IO’da `temperature` verisini ve çizgi grafiğini kontrol edin. Kapak kapalı ve manuel istek `OFF` iken probu 28 °C’ye kadar ısıtıp tekrar 27 °C’ye soğutun. Fanın açılıp kapanması ve buzzer’ın sessiz kalması beklenir. Eşikleri `FAN_SICAKLIK_AC_C` ve `FAN_SICAKLIK_KAPAT_C`, buzzer görev döngüsünü `BUZZER_PWM_YUZDESI` ayarından değiştirebilirsiniz.
