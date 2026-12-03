#include <Arduino.h>
#include <DHTesp.h>

// GPIO4'e bagli fiziksel DS18B20 sunum surumunde etkindir.
#define DS18B20_ETKIN 1
#if DS18B20_ETKIN
#include <OneWire.h>
#include <DallasTemperature.h>
#endif
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <time.h>

// 2.4 GHz Wi-Fi bilgilerini Git tarafindan dislanan yerel secrets.h dosyasina yaz.
#if __has_include("secrets.h")
#include "secrets.h"
#else
constexpr char WIFI_AGI[] = "WIFI_ADINI_YAZ";
constexpr char WIFI_PAROLASI[] = "WIFI_SIFRENI_YAZ";
#endif
constexpr unsigned long WIFI_DENEME_ARALIGI_MS = 15000;

constexpr char MQTT_SUNUCU[] = "io.adafruit.com";
constexpr uint16_t MQTT_PORTU = 8883;
constexpr unsigned long MQTT_DENEME_ARALIGI_MS = 15000;
constexpr time_t EN_ESKI_TLS_ZAMANI = 1700000000;

constexpr uint8_t DHT_PINI = 23;
constexpr uint8_t KAPAK_PINI = 27;
constexpr uint8_t YESIL_LED_PINI = 25;
constexpr uint8_t KIRMIZI_LED_PINI = 26;
constexpr uint8_t BUZZER_PINI = 19;
constexpr uint8_t ROLE_PINI = 32;

constexpr unsigned long KAPAK_ALARM_SURESI_MS = 5000;
constexpr unsigned long OLCUM_ARALIGI_MS = 2500;
constexpr uint32_t BUZZER_FREKANSI_HZ = 2000;
constexpr uint8_t PWM_COZUNURLUGU = 8;
// Pasif buzzer PWM ayari. 0 sessiz, 50 onceki ayar.
constexpr uint8_t BUZZER_PWM_YUZDESI = 15;
static_assert(BUZZER_PWM_YUZDESI <= 50, "Buzzer PWM degeri 0 ile 50 arasinda olmali.");
constexpr uint32_t BUZZER_GOREV_DONGUSU =
    (1U << PWM_COZUNURLUGU) * BUZZER_PWM_YUZDESI / 100U;

// Demo esikleri. Fan, kutu soguyana kadar acik kalir.
constexpr float FAN_SICAKLIK_AC_C = 28.0f;
constexpr float FAN_SICAKLIK_KAPAT_C = 27.0f;
static_assert(FAN_SICAKLIK_KAPAT_C < FAN_SICAKLIK_AC_C,
              "Kapatma esigi acma esiginden dusuk olmali.");

// DigiCert Global Root G2. TLS, sunucu adini ve sertifika zincirini dogrular.
const char ADAFRUIT_IO_KOK_SERTIFIKA[] = R"PEM(-----BEGIN CERTIFICATE-----
MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH
MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI
2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx
1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ
q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz
tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ
vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP
BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV
5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY
1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4
NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG
Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91
8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe
pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl
MrY=
-----END CERTIFICATE-----
)PEM";

DHTesp dht;
#if DS18B20_ETKIN
constexpr uint8_t KUTU_SICAKLIK_PINI = 4;
constexpr unsigned long SICAKLIK_YAYIN_ARALIGI_MS = 15000;
OneWire kutuVeriHatti(KUTU_SICAKLIK_PINI);
DallasTemperature kutuSensoru(&kutuVeriHatti);
QueueHandle_t kutuSicaklikKuyrugu = nullptr;
#endif
unsigned long kapakAcilisAni = 0;
unsigned long sonOlcumAni = 0;
bool kapakAcikti = false;
bool alarmAktif = false;
bool manuelFanIstegi = false;
bool sicaklikFanIstegi = false;
bool fanAcik = false;
bool buzzerHazir = false;
bool wifiBagli = false;
unsigned long sonWifiDenemesi = 0;

QueueHandle_t fanKomutKuyrugu = nullptr;
QueueHandle_t fanDurumKuyrugu = nullptr;
TaskHandle_t mqttGorevTutamaci = nullptr;
char aioKullanici[48] = {};
char aioAnahtar[96] = {};
char seriKomut[160] = {};
size_t komutUzunlugu = 0;
bool komutTasiyor = false;

void fanAyarla(bool acik) {
  // GPIO32 HIGH oldugunda BC547 rolenin IN ucunu GND'ye ceker.
  digitalWrite(ROLE_PINI, acik ? HIGH : LOW);
  fanAcik = acik;
  if (fanDurumKuyrugu != nullptr) {
    xQueueOverwrite(fanDurumKuyrugu, &acik);
  }
  Serial.println(acik ? "Fan: ACIK" : "Fan: KAPALI");
}

void wifiBaglantisiniBaslat(unsigned long simdi) {
  sonWifiDenemesi = simdi;
  Serial.printf("Wi-Fi baglantisi deneniyor: %s\n", WIFI_AGI);
  WiFi.begin(WIFI_AGI, WIFI_PAROLASI);
}

void wifiGuncelle(unsigned long simdi) {
  if (WiFi.status() == WL_CONNECTED) {
    if (!wifiBagli) {
      wifiBagli = true;
      Serial.print("Wi-Fi baglandi. IP: ");
      Serial.println(WiFi.localIP());
    }
    return;
  }

  if (wifiBagli) {
    wifiBagli = false;
    sonWifiDenemesi = simdi;
    Serial.println("Wi-Fi baglantisi kesildi.");
  }

  if (simdi - sonWifiDenemesi >= WIFI_DENEME_ARALIGI_MS) {
    Serial.printf("Wi-Fi: IP yok, durum=%d. Yeniden deneniyor.\n", static_cast<int>(WiFi.status()));
    wifiBaglantisiniBaslat(simdi);
  }
}

void mqttGorevi(void *) {
  WiFi.onEvent([](arduino_event_id_t olay, arduino_event_info_t bilgi) {
    if (olay == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
      const unsigned int neden = bilgi.wifi_sta_disconnected.reason;
      Serial.printf("Wi-Fi baglanti nedeni: %u\n", neden);
    } else if (olay == ARDUINO_EVENT_WIFI_STA_CONNECTED) {
      Serial.println("Wi-Fi: Erisim noktasi baglandi, IP bekleniyor.");
    }
  });
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
  wifiBaglantisiniBaslat(millis());

  WiFiClientSecure tls;
  tls.setCACert(ADAFRUIT_IO_KOK_SERTIFIKA);
  tls.setHandshakeTimeout(8);
  PubSubClient mqtt(tls);
  mqtt.setServer(MQTT_SUNUCU, MQTT_PORTU);
  mqtt.setSocketTimeout(5);

  char fanKomutKonusu[80];
  char fanDurumKonusu[80];
#if DS18B20_ETKIN
  char sicaklikKonusu[80];
  snprintf(sicaklikKonusu, sizeof(sicaklikKonusu), "%s/feeds/temperature", aioKullanici);
  bool ilkSicaklikYayini = true;
  unsigned long sonSicaklikYayinDenemesi = 0;
#endif
  snprintf(fanKomutKonusu, sizeof(fanKomutKonusu), "%s/feeds/cooling-cmd", aioKullanici);
  snprintf(fanDurumKonusu, sizeof(fanDurumKonusu), "%s/feeds/cooling-state", aioKullanici);

  mqtt.setCallback([&fanKomutKonusu](char *konu, uint8_t *veri, unsigned int uzunluk) {
    if (strcmp(konu, fanKomutKonusu) != 0) {
      return;
    }

    const bool ac = uzunluk == 2 && memcmp(veri, "ON", 2) == 0;
    const bool kapat = uzunluk == 3 && memcmp(veri, "OFF", 3) == 0;
    if (!ac && !kapat) {
      Serial.println("MQTT: Gecersiz fan komutu. ON veya OFF bekleniyor.");
      return;
    }

    xQueueOverwrite(fanKomutKuyrugu, &ac);
    Serial.println(ac ? "MQTT fan komutu: ON" : "MQTT fan komutu: OFF");
  });

  char istemciKimligi[24];
  snprintf(istemciKimligi, sizeof(istemciKimligi), "fan-esp32-%08lX",
           static_cast<unsigned long>(random(0x7fffffffL)));

  bool saatIstendi = false;
  bool baglantiDenendi = false;
  bool ilkFanDurumu = true;
  bool sonYayinlananFanDurumu = false;
  unsigned long sonBaglantiDenemesi = 0;

  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(100));

    const unsigned long simdi = millis();
    wifiGuncelle(simdi);
    if (!wifiBagli) {
      if (saatIstendi) {
        tls.stop();
        saatIstendi = false;
      }
      continue;
    }

    if (!saatIstendi) {
      configTime(0, 0, "pool.ntp.org", "time.google.com");
      saatIstendi = true;
      Serial.println("TLS icin saat esitlemesi baslatildi.");
    }
    if (time(nullptr) < EN_ESKI_TLS_ZAMANI) {
      continue;
    }

    if (!mqtt.connected()) {
      if (baglantiDenendi && simdi - sonBaglantiDenemesi < MQTT_DENEME_ARALIGI_MS) {
        continue;
      }
      baglantiDenendi = true;
      sonBaglantiDenemesi = simdi;
      Serial.println("MQTT: io.adafruit.com:8883 baglantisi deneniyor.");
      if (!mqtt.connect(istemciKimligi, aioKullanici, aioAnahtar)) {
        Serial.printf("MQTT baglanamadi. Durum kodu: %d\n", mqtt.state());
        continue;
      }
      Serial.println("MQTT: Adafruit IO'ya TLS ile baglandi.");
      if (!mqtt.subscribe(fanKomutKonusu, 1)) {
        Serial.println("MQTT: Fan komutu aboneligi gonderilemedi.");
        mqtt.disconnect();
        continue;
      }
      Serial.printf("MQTT abonelik gonderildi | %s\n", fanKomutKonusu);
      ilkFanDurumu = true;
#if DS18B20_ETKIN
      ilkSicaklikYayini = true;
#endif
    }

    if (!mqtt.loop()) {
      continue;
    }

    bool guncelFanDurumu;
    if (xQueuePeek(fanDurumKuyrugu, &guncelFanDurumu, 0) == pdTRUE &&
        (ilkFanDurumu || guncelFanDurumu != sonYayinlananFanDurumu)) {
      const char *durum = guncelFanDurumu ? "ON" : "OFF";
      if (mqtt.publish(fanDurumKonusu, durum)) {
        sonYayinlananFanDurumu = guncelFanDurumu;
        ilkFanDurumu = false;
        Serial.printf("MQTT fan durumu | %s = %s\n", fanDurumKonusu, durum);
      }
    }
#if DS18B20_ETKIN
    if (kutuSicaklikKuyrugu != nullptr &&
        (ilkSicaklikYayini || simdi - sonSicaklikYayinDenemesi >= SICAKLIK_YAYIN_ARALIGI_MS)) {
      float kutuSicakligi;
      if (xQueuePeek(kutuSicaklikKuyrugu, &kutuSicakligi, 0) == pdTRUE) {
        char veri[20];
        snprintf(veri, sizeof(veri), "%.2f", kutuSicakligi);
        ilkSicaklikYayini = false;
        sonSicaklikYayinDenemesi = simdi;
        if (mqtt.publish(sicaklikKonusu, veri)) {
          Serial.printf("MQTT kutu sicakligi: %s C\n", veri);
        } else {
          Serial.println("Kutu sicakligi MQTT yayinina yazilamadi.");
        }
      }
    }
#endif
  }
}

void aioBilgileriniAl(const char *bilgiler) {
  if (strcmp(WIFI_AGI, "WIFI_ADINI_YAZ") == 0) {
    Serial.println("Wi-Fi bilgilerini yerel secrets.h dosyasina yazip yeniden yukle.");
    return;
  }

  if (mqttGorevTutamaci != nullptr) {
    Serial.println("MQTT zaten baslatildi. Bilgileri degistirmek icin ESP32'yi yeniden baslat.");
    return;
  }

  char fazla[2];
  if (sscanf(bilgiler, "%47s %95s %1s", aioKullanici, aioAnahtar, fazla) != 2 ||
      strspn(aioKullanici, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-") !=
          strlen(aioKullanici)) {
    memset(aioKullanici, 0, sizeof(aioKullanici));
    memset(aioAnahtar, 0, sizeof(aioAnahtar));
    Serial.println("Bicim: AIO kullanici_adi AIO_anahtari");
    return;
  }

  if (fanKomutKuyrugu == nullptr || fanDurumKuyrugu == nullptr ||
      xTaskCreate(mqttGorevi, "mqtt", 12288, nullptr, 1, &mqttGorevTutamaci) != pdPASS) {
    memset(aioAnahtar, 0, sizeof(aioAnahtar));
    Serial.println("MQTT gorevi baslatilamadi.");
    return;
  }

  Serial.println("Adafruit IO bilgileri alindi. MQTT baslatildi.");
}

void komutlariOku() {
  while (Serial.available() > 0) {
    const char karakter = static_cast<char>(Serial.read());

    if (karakter == '\r') {
      continue;
    }

    if (karakter != '\n') {
      if (komutUzunlugu < sizeof(seriKomut) - 1) {
        seriKomut[komutUzunlugu++] = karakter;
      } else {
        komutTasiyor = true;
      }
      continue;
    }

    seriKomut[komutUzunlugu] = '\0';
    if (!komutTasiyor && strcasecmp(seriKomut, "ON") == 0) {
      manuelFanIstegi = true;
      Serial.println("Manuel fan istegi: ON");
    } else if (!komutTasiyor && strcasecmp(seriKomut, "OFF") == 0) {
      manuelFanIstegi = false;
      Serial.println("Manuel fan istegi: OFF");
    } else if (!komutTasiyor && strncmp(seriKomut, "AIO ", 4) == 0) {
      aioBilgileriniAl(seriKomut + 4);
    } else if (komutUzunlugu > 0) {
      Serial.println("Gecersiz komut. Fan icin ON/OFF, MQTT icin AIO kullan.");
    }

    memset(seriKomut, 0, komutUzunlugu);
    komutUzunlugu = 0;
    komutTasiyor = false;
  }
}

void setup() {
  pinMode(ROLE_PINI, OUTPUT);
  digitalWrite(ROLE_PINI, LOW);

  Serial.begin(115200);
  fanKomutKuyrugu = xQueueCreate(1, sizeof(bool));
  fanDurumKuyrugu = xQueueCreate(1, sizeof(bool));
  fanAyarla(false);
  dht.setup(DHT_PINI, DHTesp::DHT22);
#if DS18B20_ETKIN
  kutuSicaklikKuyrugu = xQueueCreate(1, sizeof(float));
  if (kutuSicaklikKuyrugu == nullptr) {
    Serial.println("Kutu sicakligi MQTT kuyrugu olusturulamadi.");
  }
  kutuSensoru.begin();
  kutuSensoru.setWaitForConversion(false);
  kutuSensoru.requestTemperatures();
#endif

  pinMode(KAPAK_PINI, INPUT_PULLUP);
  pinMode(YESIL_LED_PINI, OUTPUT);
  pinMode(KIRMIZI_LED_PINI, OUTPUT);
  pinMode(BUZZER_PINI, OUTPUT);

  digitalWrite(YESIL_LED_PINI, HIGH);
  digitalWrite(KIRMIZI_LED_PINI, LOW);
  digitalWrite(BUZZER_PINI, HIGH);

  if (ledcAttach(BUZZER_PINI, BUZZER_FREKANSI_HZ, PWM_COZUNURLUGU)) {
    // Terslenmis PWM, gorev dongusu sifirken aktif-LOW buzzeri susturur.
    buzzerHazir = ledcOutputInvert(BUZZER_PINI, true) && ledcWrite(BUZZER_PINI, 0);
    if (!buzzerHazir) {
      ledcDetach(BUZZER_PINI);
      pinMode(BUZZER_PINI, OUTPUT);
      digitalWrite(BUZZER_PINI, HIGH);
    }
  }

  if (!buzzerHazir) {
    Serial.println("Buzzer PWM baslatilamadi.");
  }

  Serial.println("Yerel fan testi icin ON veya OFF gonder.");
  Serial.println("Adafruit IO icin AIO kullanici_adi AIO_anahtari gonder.");
  Serial.println("Butonu 5 saniye basili tutarak kapak alarmini dene.");
}

void loop() {
  komutlariOku();

  bool fanKomutu;
  if (fanKomutKuyrugu != nullptr && xQueueReceive(fanKomutKuyrugu, &fanKomutu, 0) == pdTRUE) {
    manuelFanIstegi = fanKomutu;
  }

  const unsigned long simdi = millis();
  const bool kapakAcik = digitalRead(KAPAK_PINI) == LOW;

  if (kapakAcik != kapakAcikti) {
    kapakAcikti = kapakAcik;
    kapakAcilisAni = simdi;
    Serial.println(kapakAcik ? "Kapak: ACIK" : "Kapak: KAPALI");
  }

  const bool yeniAlarm = kapakAcik && simdi - kapakAcilisAni >= KAPAK_ALARM_SURESI_MS;
  if (yeniAlarm != alarmAktif) {
    alarmAktif = yeniAlarm;
    digitalWrite(YESIL_LED_PINI, alarmAktif ? LOW : HIGH);
    digitalWrite(KIRMIZI_LED_PINI, alarmAktif ? HIGH : LOW);
    if (buzzerHazir) {
      ledcWrite(BUZZER_PINI, alarmAktif ? BUZZER_GOREV_DONGUSU : 0);
    }
    Serial.println(alarmAktif ? "Kapak alarmi: ACIK" : "Kapak alarmi: KAPALI");
  }

  if (simdi - sonOlcumAni >= OLCUM_ARALIGI_MS) {
    sonOlcumAni = simdi;
#if DS18B20_ETKIN
    const float kutuSicakligi = kutuSensoru.getTempCByIndex(0);
    kutuSensoru.requestTemperatures();
    if (isfinite(kutuSicakligi) && kutuSicakligi >= -55.0f && kutuSicakligi <= 125.0f) {
      // Ara bolgede son sicaklik istegi korunur.
      sicaklikFanIstegi = kutuSicakligi >= FAN_SICAKLIK_AC_C ||
                          (sicaklikFanIstegi && kutuSicakligi > FAN_SICAKLIK_KAPAT_C);
      Serial.printf("Kutu: %.2f C\n", kutuSicakligi);
      if (kutuSicaklikKuyrugu != nullptr) {
        xQueueOverwrite(kutuSicaklikKuyrugu, &kutuSicakligi);
      }
    } else {
      // Gecersiz olcumde son gecerli sicaklik istegi korunur.
      if (kutuSicaklikKuyrugu != nullptr) {
        xQueueReset(kutuSicaklikKuyrugu);
      }
      Serial.println("DS18B20: gecerli olcum alinamadi.");
    }
#endif
    const TempAndHumidity olcum = dht.getTempAndHumidity();
    if (isfinite(olcum.temperature) && isfinite(olcum.humidity)) {
      Serial.printf("Ortam: %.1f C | Nem: %.1f %%\n", olcum.temperature, olcum.humidity);
    } else {
      Serial.println("DHT22 okunamadi.");
    }
  }

  const bool istenenFanDurumu = manuelFanIstegi || alarmAktif || sicaklikFanIstegi;
  if (istenenFanDurumu != fanAcik) {
    fanAyarla(istenenFanDurumu);
  }

  delay(10);
}
