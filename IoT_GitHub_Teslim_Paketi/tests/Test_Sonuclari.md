# Test senaryoları ve sonuçları

Bu belge teknik raporun 7–8. bölümlerindeki gözlemleri özetler. Son çalışan kod ve donanım için tekrar test edilmesi önerilir. Gerçek ekran kayıtlarında görülen sonuçlar ile yalnızca kaynak kodda bulunan işlevler ayrı tutulmuştur.

## Gözlenen çalışma çıktıları

| Durum | Sıcaklık | Akım | Gerilim | Güç | Titreşim |
|---|---:|---:|---:|---:|---:|
| Normal / motor kapalı | 22,1 °C | -0,1 mA | 6,34 V | 0,00 W | 0,025 m/s² |
| Uyarı / motor açık | 20,5 °C | 203,2 mA | 5,66 V | 1,16 W | 0,533 m/s² |
| Alarm testi / motor kapalı | 20,6 °C | -0,1 mA | 6,32 V | 0,00 W | 0,358 m/s² |

Kaynak: 9 Aralık 2026 tarihli gerçek telefon ekran kayıtları. Bunlar anlık ekran değerleridir, laboratuvar kalibrasyonu veya kapsamlı performans ölçümü değildir. Alarm testi, gerçek aşırı akım/ısı deneyinin yerine geçmez.

| Test | Beklenen / gözlenen sonuç | Durum | Kanıt |
|---|---|---|---|
| Yerel dashboard | ESP32 bağlı, ölçümler okunuyor | Görüldü | [Dashboard](../images/Dashboard.jpg) |
| Motor kontrolü | AÇIK / KAPALI durumu | Görüldü | [Motor açık](../images/Dashboard_Uyari.jpg), [kapalı](../images/Dashboard.jpg) |
| Titreşim uyarısı | 0,533 m/s²; uyarı, motor açık | Görüldü | [Uyarı](../images/Dashboard_Uyari.jpg) |
| Alarm testi | TEHLİKE, ALARM TESTİ, motor kapalı | Görüldü | [Alarm](../images/Alarm.jpg) |
| Arıza listesi | Kayıtlar ve ölçüm alanları | Görüldü | [Arıza hafızası](../images/Ariza_Hafizasi.jpg) |
| Canlı grafikler | Akım, sıcaklık, titreşim eğrileri | Görüldü | [Grafikler](../images/Grafikler.jpg) |
| PWM / yön | Farklı görev oranları ve durduktan sonra yön seçimi | Ayrı deney kaydı gerekli | — |
| 10 saniye sınırı | Kendiliğinden duruş | Süreli test gerekli | — |
| Yerel Wi-Fi ayrılma | İstemci kalmadığında duruş | Ayrı test gerekli | — |
| Gerçek aşırı akım / ısı | Eşik aşıldığında güvenli duruş | Kontrollü test gerekli | — |
| Kalıcı hafıza | Yeniden başlatma öncesi ve sonrası aynı kayıt | Karşılaştırma gerekli | — |
| Buzzer | Alarmda ses; başarılı resette sessizlik | Son durum doğrulanmalı | — |
| İnternet dashboard | İnternet üzerinden canlı veri ve yetkili kontrol | Eksik | — |

## Ek testleri kaydetme

Motoru sabitleyin. Her deneyi motor beslemesi ve başlangıç durumu kaydedilmiş halde yapın. Kısa devre, elle motor sıkıştırma ve aşırı ısıtma yapmayın. Güvenlik koşulları oluşmazsa başlatma komutunun reddedilmesini normal davranış olarak kaydedin.

| Tarih | Test / sürüm | Beklenen | Gerçek sonuç | Kanıt dosyası | Durum |
|---|---|---|---|---|---|
| | | | | | |

Teknik ayrıntılar: [Teknik proje raporu](../docs/Teknik_Proje_Raporu.pdf).
