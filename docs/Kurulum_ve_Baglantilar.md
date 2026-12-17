# Kurulum ve bağlantılar

Bu tablo paylaşılan ESP32 kaynak kodu ve teknik raporda tanımlanan bağlantılara dayanır. Son çalışan devreyle karşılaştırılmalıdır. Sistem mimarisi çizimi bir blok diyagramıdır; birebir fiziksel bağlantı şeması değildir.

![Mimari](../images/Sistem_Mimarisi.png)

| Sinyal | ESP32 GPIO / adres | Not |
|---|---|---|
| SDA / SCL | 21 / 22 | Ortak I2C hattı |
| INA219 | 0x40 | Motor besleme akımı; seri ölçüm |
| MPU6500 | 0x68 | İvme |
| OLED | 0x3C | 128×64 |
| PWMA | 25 | TB6612FNG PWM |
| AIN1 | 26 | Yön |
| AIN2 | 27 | Yön |
| STBY | 14 | Sürücü etkinleştirme |
| DS18B20 DATA | 4 | OneWire; uygun pull-up bağlantısını doğrulayın |
| LED | 23 | Uygun seri dirençle |
| FC-07 I/O | 33 (önerilen) | Son fiziksel bağlantı ve ses testi doğrulanmalı. GPIO 25 kullanılmamalı. |

ESP32 USB ile, motor tarafı pil grubuyla beslenir. Ortak GND bağlantısı gerekir. Motor GPIO üzerinden doğrudan sürülmez. Modüllerin besleme, lojik seviye ve akım gereksinimleri doğrulanmalıdır. Buzzer için aktif/pasif tip ve sürme yöntemi teyit edilmelidir. Motoru sabitleyin; hareketli parçalara dokunmayın.

![OLED ekran](../images/OLED.jpg)  
Gerçek geliştirme fotoğrafı.

## Yerel yapılandırma örneği

Kaynak kodundaki erişim noktası adını ve şifre alanını kendi Arduino IDE kopyanızda düzenleyin. Aşağıdaki değer yalnızca örnek yer tutucudur; gerçek şifre değildir.

```cpp
const char* ssid = "Motor_Izleme";
const char* password = "WIFI_SIFRENIZ";
```

Açık depoda gerçek şifre, token veya API anahtarı bulunmamalıdır. İsterseniz gerçek değerleri yerel `secrets.h` dosyasına taşıyabilirsiniz; bu durumda kaynak kodun da o dosyayı kullanacak şekilde düzenlenmesi gerekir. `.gitignore` yerel sır dosyalarını hariç tutmak üzere hazırlanmıştır; kaynak kod içine yazılmış değerleri kendiliğinden gizlemez.

Gerçek şifre daha önce commit edildiyse değiştirilmeli; gerektiğinde eski commit geçmişi de temizlenmelidir. Motoru doğrudan internete açmayın.
