# Akıllı Motor Anomali Tespit Sistemi

**ESP32 tabanlı Akıllı Motor İzleme ve Koruma Sistemi**  
Nesnelerin İnterneti (IoT) dersi — Dönem sonu projesi (Proje 22)

![Projenin gerçek prototipi](images/Proje.jpg)

## Projenin amacı

DC motorun sıcaklık, akım, gerilim, güç ve titreşim değerlerini anlık izlemek; eşik tabanlı anomali tespiti yapmak ve tehlikeli koşullarda motoru otomatik olarak durdurmak amacıyla geliştirilen eğitim prototipidir. Kullanıcı motoru yerel Wi-Fi ağı üzerinden tarayıcı ile yönetebilir. Ölçümler OLED ekranda ve web dashboard üzerinde görüntülenir.

## Proje ekibi

- Mustafa Bozduman
- Muhammed Mert Bekdemir
- Barış Çağlar Kuş

## Sistem mimarisi

![Sistem blok diyagramı](images/Sistem_Mimarisi.png)

Sensörler → ESP32 üzerinde veri işleme ve eşik kontrolü → OLED, yerel web dashboard, motor sürücüsü ve kalıcı hafıza. Koruma kararları ESP32 üzerinde verilir.

## Donanım ve iletişim yöntemleri

| Bileşen | Görev | Arayüz |
|---|---|---|
| ESP32 Dev Module | Ana kontrol birimi ve web sunucusu | Wi-Fi, GPIO |
| INA219 | Akım, gerilim ve güç ölçümü | I2C, 0x40 |
| MPU6500 | Üç eksenli ivme ve titreşim göstergesi | I2C, 0x68 |
| DS18B20 | Sıcaklık ölçümü | OneWire |
| TB6612FNG | DC motor sürücüsü | PWM, yön, STBY |
| SSD1306 OLED (128×64) | Yerel ekran | I2C, 0x3C |
| LED | Görsel durum ve alarm | GPIO |
| FC-07 buzzer | Sesli alarm için eklenen modül | GPIO 33, 2500 Hz; fiziksel ses testi doğrulanmalı |
| DC motor, 4 AA pil, USB, breadboard | Motor, besleme ve prototip bağlantıları | — |

## Sistem özellikleri

- Anlık sıcaklık, akım, gerilim, güç ve titreşim ölçümü.
- Telefon veya bilgisayardan yerel web dashboard erişimi.
- Motor başlatma/durdurma, PWM hız ayarı ve ileri/geri yön seçimi.
- Eşik aşımlarında otomatik motor durdurma ve alarm kaydı.
- 10 saniye çalışma sınırı ve AP'de istemci kalmadığında durdurma (kaynak kodda tanımlı).
- Canlı akım, sıcaklık ve titreşim grafikleri; tarayıcıda son 60 geçerli örnek.
- Preferences (NVS) ile son 20 arıza kaydı ve motor durduğunda toplam çalışma süresi kaydı.
- Alarm testi ve güvenli koşullarda alarm sıfırlama.

## Yazılım

Arduino IDE, C/C++, HTML, CSS, JavaScript, HTTP, JSON, I2C, OneWire, PWM ve ESP32 Preferences kullanılmıştır. Web arayüzü ESP32 tarafından sunulur.

Ana kaynak dosya: [Motor_Izleme.ino](Motor_Izleme.ino).

| Fonksiyon | Görev |
|---|---|
| `setup()` | Donanım, sensör, ekran, hafıza ve ağ başlangıcı |
| `loop()` | Sensör okumaları, komutlar ve koruma denetimleri |
| `motorCalistir()` / `motorDurdur()` | Motor kontrolü ve süre yönetimi |
| `durumKontrol()` / `tehlike()` | Eşik denetimi ve alarm |
| `alarmSifirla()` | Güvenli koşullarda alarmı temizleme |
| `titresimOku()` / `veriGonder()` | İvme işleme ve panel verileri |

## Kurulum ve çalıştırma

1. Arduino IDE'yi kurun ve Boards Manager üzerinden Espressif Systems ESP32 kart paketini yükleyin.
2. Library Manager üzerinden `Adafruit INA219`, `Adafruit GFX Library`, `Adafruit SSD1306`, `OneWire` ve `DallasTemperature` kütüphanelerini yükleyin. WiFi, WebServer, Wire ve Preferences kart paketiyle gelir.
3. [Bağlantı ve yapılandırma rehberine](docs/Kurulum_ve_Baglantilar.md) göre donanımı, motor enerjisi kapalıyken hazırlayın.
4. `Motor_Izleme.ino` ve `secrets.example.h` dosyalarını indirin; bilgisayarınızda `Motor_Izleme` adlı aynı klasöre koyun.
5. `secrets.example.h` dosyasının bir kopyasını `secrets.h` adıyla oluşturun. Sadece bu yerel kopyada `MOTOR_AP_PASSWORD` değerine kendi 8–63 baytlık (tercihen ASCII) şifrenizi yazın. `Motor_Izleme.ino` dosyasını Arduino IDE ile açın. Gerçek şifreyi veya `secrets.h` dosyasını GitHub'a yüklemeyin. Örnek dosya boş şifrelidir; gerçek yerel yapılandırma olmadan derleme tamamlanmaz.
6. Kartı `ESP32 Dev Module` olarak seçip USB üzerinden uygun portu belirleyin. Derleyin ve yükleyin.
7. Seri monitörü 115200 baud hızında açın; sensör başlangıcını ve IP adresini kontrol edin.
8. Telefonu `Motor_Izleme` ağına bağlayın. Tarayıcıda seri monitörde gösterilen adresi (varsayılan `http://192.168.4.1`) açın. Bu ağın internet bağlantısı olmaması mevcut yerel sürümde beklenen davranıştır.
9. Motoru sabitleyin, güç beslemesini bağlayın ve [test senaryolarını](tests/Test_Sonuclari.md) uygulayın.

Kütüphane ve kart paketi sürümleri kullanılan son derleme ortamından doğrulanmalıdır.

## Güvenlik eşikleri

| Ölçüm | Uyarı | Tehlike |
|---|---:|---:|
| Sıcaklık | 40 °C | 50 °C |
| Mutlak akım | 300 mA | 500 mA |
| Titreşim | 0,50 m/s² | 1,00 m/s² |

Akım ve titreşim eşikleri motor çalışırken 500 ms başlangıç toleransından sonra değerlendirilir; mutlak akım ≥ 1000 mA ise bu tolerans beklenmez. Sıcaklık denetimi motor kapalıyken de yapılır. Bu değerler deney prototipi içindir, endüstriyel güvenlik standardı değildir.

## Dashboard ve gerçek çalışma çıktıları

Aşağıdaki görüntüler gerçek telefon ekran kayıtlarından alınmıştır; simülasyon değildir.

| Normal çalışma durumu | Uyarı durumu | Alarm testi |
|:---:|:---:|:---:|
| <img src="images/Dashboard.jpg" width="220" alt="Normal durum"> | <img src="images/Dashboard_Uyari.jpg" width="220" alt="Uyarı durumu"> | <img src="images/Alarm.jpg" width="220" alt="Alarm testi"> |

| Canlı grafikler | Arıza geçmişi |
|:---:|:---:|
| <img src="images/Grafikler.jpg" width="240" alt="Canlı grafikler"> | <img src="images/Ariza_Hafizasi.jpg" width="240" alt="Arıza geçmişi"> |

[Donanım ve diğer görseller](images/) · [Test sonuçları ve doğrulama planı](tests/Test_Sonuclari.md)

## Güvenlik ve mevcut sınırlılıklar

- Mevcut dashboard **yerel ağda** çalışır; internet üzerinden uzaktan erişim henüz uygulanmış/doğrulanmış değildir. Dersin internet tabanlı dashboard isterinin ayrıca tamamlanması gerekir.
- Yerel HTTP arayüzü doğrudan internete açılmamalıdır. İnternet erişiminde kimlik doğrulama, şifreli iletişim ve güvenli bağlantı kesintisi davranışı gereklidir.
- PWM yüzdesi gerçek RPM ölçümü değildir. Titreşim göstergesi kalibre edilmiş endüstriyel ölçüm değildir.
- Eşik tabanlı anomali tespiti, makine öğrenmesiyle arıza sınıflandırması yapmaz.
- Güncel kaynakta buzzer GPIO 33 ve 2500 Hz ile sürülür. Fiziksel ses testi, hafıza kalıcılığı ve bazı otomatik koruma testleri ayrıca doğrulanmalıdır.
- Paylaşım sürümünde erişim noktası adı ve parolası `secrets.h` üzerinden okunur. `.gitignore` Git ile yapılan işlemlerde bu yerel dosyayı hariç tutar; tarayıcıdan elle yüklerken dosyayı seçmeyin. Önceden yayımlanmış gerçek parolayı değiştirin.
- Bu yapılandırma ayrımı dışındaki kaynak kod korunmuştur; paylaşım sürümü için kart üzerinde derleme ve yeniden test henüz yapılmamıştır.
- Motoru elle sıkıştırmayın, kısa devre oluşturmayın veya sensörü aşırı ısıtmayın.

## Belgeler ve video

- [Teknik proje raporu (PDF, paylaşım sürümü)](docs/Teknik_Proje_Raporu.pdf)
- [Kurulum ve GPIO bağlantıları](docs/Kurulum_ve_Baglantilar.md)
- [Test sonuçları](tests/Test_Sonuclari.md)
- [Proje tanıtım videosu (YouTube)](https://youtu.be/AqsJQCRsr0s)
- Ders isterinde video süresi 15–20 dakikadır. Bağlantının erişimi ve video süresi teslim öncesinde ekip tarafından kontrol edilmelidir.

## Kaynaklar

- [Espressif Arduino-ESP32 Wi-Fi](https://docs.espressif.com/projects/arduino-esp32/en/latest/libraries/wifi.html)
- [Espressif Preferences](https://docs.espressif.com/projects/arduino-esp32/en/latest/libraries/preferences.html)
- [INA219 – Texas Instruments](https://www.ti.com/product/INA219)
- [DS18B20 – Analog Devices](https://www.analog.com/en/products/DS18B20.html)
- [SSD1306 OLED – Adafruit](https://learn.adafruit.com/monochrome-oled-breakouts/arduino-library-and-examples)
