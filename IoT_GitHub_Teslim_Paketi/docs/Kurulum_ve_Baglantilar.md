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
| FC-07 I/O | 33 (güncel kaynak kodu) | 2500 Hz (tone); son fiziksel bağlantı ve ses testi doğrulanmalı. GPIO 25 motor PWM pinidir. |

ESP32 USB ile, motor tarafı pil grubuyla beslenir. Ortak GND bağlantısı gerekir. Motor GPIO üzerinden doğrudan sürülmez. Modüllerin besleme, lojik seviye ve akım gereksinimleri doğrulanmalıdır. Buzzer için aktif/pasif tip ve sürme yöntemi teyit edilmelidir. Motoru sabitleyin; hareketli parçalara dokunmayın.

![OLED ekran](../images/OLED.jpg)  
Gerçek geliştirme fotoğrafı.

## Yerel yapılandırma

1. `Motor_Izleme.ino` ve `secrets.example.h` dosyalarını bilgisayarınızdaki `Motor_Izleme` klasörüne koyun.
2. `secrets.example.h` dosyasını kopyalayıp `secrets.h` olarak adlandırın. Windows'ta dosya uzantılarının görünür olduğundan emin olun (`secrets.h.txt` olmamalı).
3. Yalnızca `secrets.h` dosyasında boş parola alanını kendi şifrenizle doldurun. Örnek dosyayı değiştirmeyin.

```cpp
#pragma once
#define MOTOR_AP_SSID "Motor_Izleme"
#define MOTOR_AP_PASSWORD ""  // Yerel kopyada 8–63 baytlık kendi parolanızı girin.
```

Örnek boş değer gerçek şifre değildir. Kod gerçek yerel dosya olmadan veya parola uygun uzunlukta değilse derlenmez. Arduino IDE'de kart ve port seçimini yapıp doğrulayın, motor beslemesi kapalıyken yükleyin. Ardından seri monitörde IP adresini kontrol edin. Telefonu ayarladığınız ağa bağlayın ve yerel IP adresini tarayıcıda açın.

Açık depoya yalnızca `secrets.example.h` yüklenir. `secrets.h` dosyası `.gitignore` kapsamındadır; web üzerinden elle dosya yüklerken kesinlikle seçilmemelidir. Gerçek şifre daha önce commit edildiyse değiştirilmelidir; eski commit geçmişinde bulunabilir. Motorun yerel HTTP panelini doğrudan internete açmayın.
