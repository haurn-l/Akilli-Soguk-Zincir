# Akıllı Soğuk Zincir ve İlaç Gıda Lojistik Takip Ağı

ESP32 tabanlı prototip, kutu kapağını izler, ortam sıcaklığını ve nemini ölçer ve Adafruit IO üzerinden röleli fanı kontrol eder. Kutunun iç sıcaklığı için DS18B20 ölçümü ve MQTT yayını hazırlandı. Fiziksel DS18B20 bağlantısı ve bu hattın uçtan uca testi bekliyor.

## Sistem

- ESP32, DHT22, DS18B20, kapak butonu, yeşil ve kırmızı LED, pasif buzzer, BC547, 5 V röle modülü ve 5 V fan.
- ESP32 USB’den beslenir. Röle ve fan harici 5 V adaptör kullanır. BC547 sürücüsü için iki devre ortak GND kullanır.
- Kapak 5 saniye açık kaldığında kırmızı LED, buzzer ve fan etkinleşir. Kapak kapanınca fan son manuel isteğe döner.
- Fan, prototipte soğutma komutunu temsil eder. Gerçek soğuk zincir depolaması aktif soğutma ve sıcaklık doğrulaması gerektirir.

[Ayrıntılı bağlantılar ve test tablosu](docs/devre-ve-test.md)

## Kurulum

1. Arduino IDE’de Espressif Systems **esp32** kart paketini kurun. Kart olarak **ESP32 Dev Module** ve bağlı seri portu seçin.
2. Kütüphane Yöneticisi’nden **DHT sensor library for ESPx** (DHTesp) ve **PubSubClient** kurun. DS18B20 etkinleştirilirse **OneWire** ve **DallasTemperature** da gerekir.
3. `firmware/Akilli_Soguk_Zincir/Akilli_Soguk_Zincir.ino` dosyasını Arduino IDE’de açın. Aynı klasörde `secrets.h.example` dosyasını `secrets.h` adıyla kopyalayıp 2,4 GHz Wi-Fi bilgilerini bu yerel dosyaya girin.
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

Dashboard’dan `ON` ve ardından `OFF` gönderin. Röle ve fanı fiziksel olarak gözleyin ve `cooling-state` değerini karşılaştırın. Manuel istek `OFF` iken kapak butonunu en az 5 saniye basılı tutun. LED ve buzzer ile birlikte fan başlamalı, butonu bırakınca fan durmalı. DHT22’yi seri çıktıda doğrulayın.

DS18B20’yi bağlamak için [bağlantı tablosunu](docs/devre-ve-test.md) izleyin. Sketch’te `DS18B20_ETKIN` değerini `1` yapın. Seri Monitör’de `Kutu:` satırını, Adafruit IO’da `temperature` verisini ve çizgi grafiğini kontrol edin.
