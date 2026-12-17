#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_INA219.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <math.h>
#include <Preferences.h>

#define PWMA 25
#define AIN1 26
#define AIN2 27
#define STBY 14
#define TEMP_PIN 4
#define LED_PIN 23
#define MPU_ADDR 0x68
#define BUZZER_PIN 33

// Gerçek kimlik bilgileri yalnızca yerel secrets.h dosyasında tutulur.
// Kurulum: secrets.example.h dosyasını secrets.h olarak kopyalayın.
#include "secrets.h"

static_assert(sizeof(MOTOR_AP_PASSWORD) >= 9 && sizeof(MOTOR_AP_PASSWORD) <= 64,
              "Wi-Fi AP password must contain 8-63 bytes.");
const char* ssid = MOTOR_AP_SSID;
const char* password = MOTOR_AP_PASSWORD;

const float ISI_UYARI = 40.0;
const float AKIM_UYARI = 300.0;
const float TIT_UYARI = 0.50;

const float ISI_TEHLIKE = 50.0;
const float AKIM_TEHLIKE = 500.0;
const float TIT_TEHLIKE = 1.00;

const unsigned long MOTOR_SURESI = 10000;

WebServer server(80);

Adafruit_INA219 ina219;
Adafruit_SSD1306 display(128, 64, &Wire, -1);
OneWire oneWire(TEMP_PIN);
DallasTemperature sensors(&oneWire);

float sicaklik = NAN;
float gerilim = 0;
float akim = 0;
float guc = 0;
float titresim = 0;

float ortX = 0, ortY = 0, ortZ = 0;
float titresimKare = 0;

bool ilkIvme = true;
bool motorAktif = false;
bool sistemHazir = false;
bool alarmAktif = false;
bool olcumHazir = false;

String durum = "BEKLIYOR";
String neden = "";
Preferences hafiza;

bool hafizaHazir = false;

int motorHizi = 100;
bool ileriYon = true;

uint64_t toplamSure = 0;

unsigned long sonDurma = 0;


#define MAX_KAYIT 20

struct ArizaKaydi {
  char sebep[32];
  float isi;
  float akim;
  float volt;
  float guc;
  float tit;
  unsigned long zaman;
};

ArizaKaydi kayitlar[MAX_KAYIT];
int kayitSayisi = 0;
unsigned long toplamKayit = 0;

void arizaKaydet(String sebep) {

  if (kayitSayisi >= MAX_KAYIT) {
    for (int i = 1; i < MAX_KAYIT; i++) {
      kayitlar[i - 1] = kayitlar[i];
    }
    kayitSayisi = MAX_KAYIT - 1;
  }

  ArizaKaydi &k = kayitlar[kayitSayisi];

  sebep.toCharArray(k.sebep, sizeof(k.sebep));

  k.isi = sicaklik;
  k.akim = akim;
  k.volt = gerilim;
  k.guc = guc;
  k.tit = titresim;
  k.zaman = millis() / 1000;

  kayitSayisi++;
  toplamKayit++;

  if (hafizaHazir) {
    hafiza.putBytes(
      "arizalar", kayitlar, sizeof(kayitlar)
    );

    hafiza.putInt("kayit", kayitSayisi);
    hafiza.putULong("toplam", toplamKayit);
  }
}

unsigned long motorBaslangic = 0;
uint64_t calismaSuresi() {
  if (motorAktif) {
    return toplamSure +
           (millis() - motorBaslangic);
  }
  return toplamSure;
}
unsigned long sonIvme = 0;
unsigned long sonAkim = 0;
unsigned long sonEkran = 0;
unsigned long sonSicaklik = 0;

// TELEFON KONTROL PANELI
const char PANEL[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="UTF-8">
<meta name="viewport"
content="width=device-width, initial-scale=1">
<title>Motor Izleme</title>
<style>
body {
 background:#101820;
 color:white;
 font-family:Arial;
 text-align:center;
 margin:16px;
}
h2 {color:#67d9ff;}
.grid {
 display:grid;
 grid-template-columns:1fr 1fr;
 gap:10px;
}
.card {
 background:#202e3b;
 padding:18px 6px;
 border-radius:12px;
}
.value {
 font-size:24px;
 font-weight:bold;
 margin-top:8px;
}
button {
 width:100%;
 padding:16px;
 margin-top:10px;
 border:0;
 border-radius:10px;
 color:white;
 font-size:17px;
 font-weight:bold;
}
.start {background:#168549;}
.stop {background:#c62828;}
.reset {background:#345d9d;}
.test {background:#aa7100;}
#status {
 padding:16px;
 margin-top:14px;
 border-radius:10px;
 font-weight:bold;
}
</style>
</head>
<h2>CANLI OLCUM GRAFIKLERI</h2>

<p>Akim (mA)</p>
<canvas id="grafikAkim"></canvas>

<p>Sicaklik (C)</p>
<canvas id="grafikIsi"></canvas>

<p>Titresim (m/s2)</p>
<canvas id="grafikTit"></canvas>

<style>
canvas {
  width:100%;
  height:160px;
  background:#202e3b;
  border-radius:12px;
  margin-bottom:15px;
}
</style>

<script>
const gecmis = {
  akim: [],
  isi: [],
  tit: []
};

const MAX_VERI = 60;

function veriEkle(dizi, deger) {
  dizi.push(deger);
  if(dizi.length > MAX_VERI) {
    dizi.shift();
  }
}

function grafikCiz(id, veriler, renk) {
  const c = document.getElementById(id);
  if (!c.clientWidth) return;

  c.width = c.clientWidth;
  c.height = 160;

  const ctx = c.getContext('2d');
  const w = c.width;
  const h = c.height;

  ctx.clearRect(0, 0, w, h);

  if(veriler.length < 2) return;

  let min = Math.min(...veriler);
  let max = Math.max(...veriler);

  if(max === min) {
    min -= 0.5;
    max += 0.5;
  }

  const sol = 48;
  const sag = 10;
  const ust = 15;
  const alt = 15;

  ctx.font = '10px Arial';

  for(let i=0; i<=4; i++) {
    const y = ust + i*(h-ust-alt)/4;

    ctx.strokeStyle = '#40505f';
    ctx.beginPath();
    ctx.moveTo(sol,y);
    ctx.lineTo(w-sag,y);
    ctx.stroke();

    ctx.fillStyle = '#ffffff';
    ctx.fillText(
      (max-i*(max-min)/4).toFixed(2),
      2,y+3
    );
  }

  ctx.strokeStyle = renk;
  ctx.lineWidth = 2;
  ctx.beginPath();

  veriler.forEach((v,i)=>{
    const x = sol + i*(w-sol-sag)/
      (MAX_VERI-1);

    const y = h-alt -
      (v-min)/(max-min)*(h-ust-alt);

    if(i===0) ctx.moveTo(x,y);
    else ctx.lineTo(x,y);
  });

  ctx.stroke();
}

let grafikOkunuyor = false;

async function grafikGuncelle() {
  if(grafikOkunuyor) return;
  grafikOkunuyor = true;

  try {
    const r = await fetch('/data', {
      cache:'no-store'
    });

    if(!r.ok) return;

    const d = await r.json();

    const a = parseFloat(d.akim);
    const t = parseFloat(d.isi);
    const v = parseFloat(d.tit);

    if(Number.isFinite(a))
      veriEkle(gecmis.akim,a);

    if(Number.isFinite(t))
      veriEkle(gecmis.isi,t);

    if(Number.isFinite(v))
      veriEkle(gecmis.tit,v);

    grafikCiz('grafikAkim',
      gecmis.akim,'#38bdf8');

    grafikCiz('grafikIsi',
      gecmis.isi,'#fb923c');

    grafikCiz('grafikTit',
      gecmis.tit,'#c084fc');

  } catch(e) {
    // Baglanti yoksa yeni veri ekleme
  } finally {
    grafikOkunuyor = false;
  }
}

setInterval(grafikGuncelle,500);
grafikGuncelle();
</script>
<h2>MOTOR KONTROL AYARLARI</h2>

<div class="card">
  Toplam Calisma Suresi
  <div class="value" id="toplamSure">
    00:00:00
  </div>
</div>

<div class="card">
  <h3>Motor Donus Yonu</h3>

  <p id="yonBilgi">ILERI</p>

  <button class="start"
    onclick="yonAyarla('ileri')">
    ILERI
  </button>

  <button class="reset"
    onclick="yonAyarla('geri')">
    GERI
  </button>
</div>

<div class="card">
  <h3>Motor Hiz Kontrolu</h3>

  <div class="value" id="hizBilgi">
    %100
  </div>

  <input
    type="range"
    id="hizCubugu"
    min="0"
    max="100"
    step="5"
    value="100"
    style="width:95%"
    oninput="hizGoster(this.value)"
    onchange="hizAyarla(this.value)"
  >

  <p>%0 - %100 PWM</p>
</div>

<p id="ayarMesaji"></p>
<p id="hafizaBilgi"></p>

<script>

function hizGoster(v) {
  document.getElementById(
    'hizBilgi'
  ).innerText = '%' + v;
}

async function hizAyarla(v) {

  try {
    const r = await fetch(
      '/hiz?deger=' + v,
      {method:'POST'}
    );

    document.getElementById(
      'ayarMesaji'
    ).innerText = await r.text();

  } catch(e) {
    document.getElementById(
      'ayarMesaji'
    ).innerText = 'Baglanti hatasi';
  }
}

async function yonAyarla(v) {

  try {
    const r = await fetch(
      '/yon?deger=' + v,
      {method:'POST'}
    );

    document.getElementById(
      'ayarMesaji'
    ).innerText = await r.text();

    if(r.ok) {
      document.getElementById(
        'yonBilgi'
      ).innerText = v.toUpperCase();
    }

  } catch(e) {
    document.getElementById(
      'ayarMesaji'
    ).innerText = 'Baglanti hatasi';
  }
}

async function sureGuncelle() {

  try {
    const r = await fetch('/sure', {
      cache:'no-store'
    });

    if(r.ok) {
      document.getElementById(
        'toplamSure'
      ).innerText = await r.text();
    }

  } catch(e) {}
}

async function ayarlariOku() {

  try {
    const r = await fetch('/ayarlar', {
      cache:'no-store'
    });

    const d = await r.json();

    document.getElementById(
      'hizCubugu'
    ).value = d.hiz;

    hizGoster(d.hiz);

    document.getElementById(
      'yonBilgi'
    ).innerText = d.yon.toUpperCase();

    document.getElementById(
      'hafizaBilgi'
    ).innerText = d.hafiza ?
      'Kalici hafiza aktif' :
      'Kalici hafiza hatasi';

  } catch(e) {}
}

setInterval(sureGuncelle, 1000);

sureGuncelle();
ayarlariOku();

</script>
<body>

<h2>AKILLI MOTOR IZLEME</h2>
<p id="baglanti">Baglaniyor...</p>

<div class="grid">
<div class="card">Sicaklik
<div class="value" id="isi">--</div></div>

<div class="card">Akim
<div class="value" id="akim">--</div></div>

<div class="card">Gerilim
<div class="value" id="volt">--</div></div>

<div class="card">Guc
<div class="value" id="guc">--</div></div>

<div class="card">Titresim
<div class="value" id="tit">--</div></div>

<div class="card">Motor
<div class="value" id="motor">--</div></div>
</div>

<div id="status">BEKLIYOR</div>
<p id="neden"></p>
<p id="mesaj"></p>

<button class="start" id="start"
onclick="komut('/start')">
MOTORU BASLAT
</button>

<button class="stop"
onclick="komut('/stop')">
MOTORU DURDUR
</button>

<button class="reset"
onclick="komut('/reset')">
ALARMI SIFIRLA
</button>

<button class="test"
onclick="komut('/test')">
ALARM TESTI
</button>

<script>
const el = id => document.getElementById(id);

async function komut(url) {
 try {
  const r = await fetch(url, {method:'POST'});
  el('mesaj').innerText = await r.text();
  await guncelle();
 } catch(e) {
  el('mesaj').innerText = 'Komut iletilemedi!';
 }
}

async function guncelle() {
 try {
  const r = await fetch('/data', {cache:'no-store'});
  const d = await r.json();

  el('isi').innerText = d.isi + ' C';
  el('akim').innerText = d.akim + ' mA';
  el('volt').innerText = d.volt + ' V';
  el('guc').innerText = d.guc + ' W';
  el('tit').innerText = d.tit + ' m/s2';
  el('motor').innerText = d.motor;
  el('status').innerText = d.durum;
  el('neden').innerText = d.neden;
  el('baglanti').innerText = 'ESP32 BAGLI';
  el('start').disabled = !d.hazir;

  el('status').style.background =
   d.durum === 'TEHLIKE' ? '#c62828' :
   d.durum === 'UYARI' ? '#aa7100' :
   d.durum === 'NORMAL' ? '#168549' :
   '#555555';

 } catch(e) {
  el('baglanti').innerText = 'BAGLANTI KESILDI';
  el('start').disabled = true;
 }
}

el('start').disabled = true;
setInterval(guncelle, 700);
guncelle();
</script>
<h2>ARIZA GECMISI</h2>

<div id="arizaListesi">
Henuz ariza kaydi yok.
</div>

<button class="stop" onclick="kayitSil()">
ARIZA GECMISINI TEMIZLE
</button>

<script>
async function arizaGuncelle() {
  try {
    const r = await fetch('/arizalar', {
      cache: 'no-store'
    });

    if(r.ok) {
      document.getElementById(
        'arizaListesi'
      ).innerHTML = await r.text();
    }
  } catch(e) {}
}

async function kayitSil() {
  if (!confirm('Tum ariza kayitlari silinsin mi?'))
    return;

  await fetch('/kayitsil', {
    method: 'POST'
  });

  arizaGuncelle();
}

setInterval(arizaGuncelle, 2000);
arizaGuncelle();
</script>
</body>
</html>
)HTML";

void motorDurdur() {

  digitalWrite(STBY, LOW);
  analogWrite(PWMA, 0);

  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, LOW);

  if (motorAktif) {
    toplamSure += millis() - motorBaslangic;

    motorAktif = false;
    sonDurma = millis();

    if (hafizaHazir) {
      hafiza.putULong64("sure", toplamSure);
    }
  }
}

// TEHLIKE ALARMI
void tehlike(String sebep) {
  motorDurdur();

  if (!alarmAktif) {
    arizaKaydet(sebep);
  }

  alarmAktif = true;
  durum = "TEHLIKE";
  neden = sebep;

  digitalWrite(LED_PIN, HIGH);
  buzzerOn();

  Serial.print("MOTOR DURDURULDU: ");
  Serial.println(sebep);
}

bool motorCalistir() {

  if (!sistemHazir || !olcumHazir ||
      alarmAktif || motorAktif ||
      motorHizi == 0) {
    return false;
  }

  if (millis() - sonDurma < 1000) {
    return false;
  }

  if (!isfinite(sicaklik) ||
      sicaklik >= ISI_TEHLIKE) {
    tehlike("YUKSEK ISI");
    return false;
  }

  if (gerilim < 4.0 || gerilim > 6.6) {
    return false;
  }

  digitalWrite(STBY, LOW);

  digitalWrite(AIN1, ileriYon ? HIGH : LOW);
  digitalWrite(AIN2, ileriYon ? LOW : HIGH);

  analogWrite(PWMA, motorHizi * 255 / 100);

  motorBaslangic = millis();
  motorAktif = true;

  digitalWrite(STBY, HIGH);

  return true;
}

// ALARM SIFIRLAMA
bool alarmSifirla() {
  if (sistemHazir && olcumHazir &&
      !motorAktif &&
      sicaklik < ISI_UYARI &&
      fabs(akim) < AKIM_UYARI &&
      titresim < TIT_UYARI) {

    alarmAktif = false;
    durum = "NORMAL";
    neden = "";

    digitalWrite(LED_PIN, LOW);
    buzzerOff();

    return true;
  }
  return false;
}

// MPU6500
bool mpuYaz(byte reg, byte deger) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(deger);
  return Wire.endTransmission() == 0;
}

bool mpuBaslat() {
  if (!mpuYaz(0x6B, 0x00)) return false;
  delay(100);

  return mpuYaz(0x1C, 0x00) &&
         mpuYaz(0x1D, 0x03);
}

// TITRESIM
bool titresimOku() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);

  if (Wire.endTransmission(false) != 0)
    return false;

  if (Wire.requestFrom(MPU_ADDR, 6) != 6)
    return false;

  int16_t x = (Wire.read() << 8) | Wire.read();
  int16_t y = (Wire.read() << 8) | Wire.read();
  int16_t z = (Wire.read() << 8) | Wire.read();

  float ax = x * 9.80665 / 16384.0;
  float ay = y * 9.80665 / 16384.0;
  float az = z * 9.80665 / 16384.0;

  if (ilkIvme) {
    ortX = ax;
    ortY = ay;
    ortZ = az;
    ilkIvme = false;
  }

  ortX = 0.98 * ortX + 0.02 * ax;
  ortY = 0.98 * ortY + 0.02 * ay;
  ortZ = 0.98 * ortZ + 0.02 * az;

  float dx = ax - ortX;
  float dy = ay - ortY;
  float dz = az - ortZ;

  float kare = dx*dx + dy*dy + dz*dz;

  titresimKare =
    0.95 * titresimKare + 0.05 * kare;

  titresim = sqrt(titresimKare);
  return true;
}

// OTOMATIK KORUMA
void durumKontrol() {
  if (alarmAktif || !olcumHazir) return;

  durum = "NORMAL";
  neden = "";
  digitalWrite(LED_PIN, LOW);

  if (sicaklik >= ISI_TEHLIKE) {
    tehlike("YUKSEK ISI");
    return;
  }

  if (motorAktif) {
    if (fabs(akim) >= 1000.0) {
      tehlike("YUKSEK AKIM");
      return;
    }

    if (millis() - motorBaslangic >= 500) {
      if (fabs(akim) >= AKIM_TEHLIKE) {
        tehlike("YUKSEK AKIM");
        return;
      }

      if (titresim >= TIT_TEHLIKE) {
        tehlike("TITRESIM");
        return;
      }

      if (fabs(akim) >= AKIM_UYARI ||
          titresim >= TIT_UYARI) {
        durum = "UYARI";
        digitalWrite(LED_PIN, HIGH);
      }
    }
  }

  if (sicaklik >= ISI_UYARI) {
    durum = "UYARI";
    digitalWrite(LED_PIN, HIGH);
  }
}

// OLED EKRAN
void ekranGuncelle() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);

  display.print("Isi: ");
  display.print(sicaklik, 1);
  display.println(" C");

  display.print("Gerilim: ");
  display.print(gerilim, 2);
  display.println(" V");

  display.print("Akim: ");
  display.print(akim, 1);
  display.println(" mA");

  display.print("Guc: ");
  display.print(guc / 1000.0, 2);
  display.println(" W");

  display.print("Tit: ");
  display.print(titresim, 2);
  display.println(" m/s2");

  display.print("MOTOR: ");
  display.println(motorAktif ? "ACIK" : "KAPALI");

  display.print("DURUM: ");
  display.println(durum);

  if (alarmAktif) display.println(neden);

  display.display();
}

// TELEFONA SENSOR VERISI
void veriGonder() {
  String json = "{";

  json += "\"isi\":\"";
  json += isfinite(sicaklik) ?
          String(sicaklik, 1) : "--";
  json += "\",";

  json += "\"akim\":\"" + String(akim, 1) + "\",";
  json += "\"volt\":\"" + String(gerilim, 2) + "\",";
  json += "\"guc\":\"" + String(guc / 1000.0, 2) + "\",";
  json += "\"tit\":\"" + String(titresim, 3) + "\",";

  json += "\"motor\":\"";
  json += motorAktif ? "ACIK" : "KAPALI";
  json += "\",";

  json += "\"durum\":\"" + durum + "\",";
  json += "\"neden\":\"" + neden + "\",";

  json += "\"hazir\":";
  json += (sistemHazir && olcumHazir &&
           !alarmAktif && !motorAktif) ?
           "true" : "false";

  json += "}";

  server.send(200, "application/json", json);
}

// WIFI KURULUMU
void wifiBaslat() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);

  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", PANEL);
  });

  server.on("/data", HTTP_GET, veriGonder);

  server.on("/start", HTTP_POST, []() {
    bool sonuc = motorCalistir();
    server.send(sonuc ? 200 : 409, "text/plain",
      sonuc ? "Motor baslatildi" :
      "Motor baslatilamadi. Pil ve alarmi kontrol edin.");
  });

  server.on("/stop", HTTP_POST, []() {
    motorDurdur();
    server.send(200, "text/plain", "Motor durdu");
  });

  server.on("/reset", HTTP_POST, []() {
    bool sonuc = alarmSifirla();
    server.send(sonuc ? 200 : 409, "text/plain",
      sonuc ? "Alarm sifirlandi" :
              "Alarm sifirlanamadi");
  });

  server.on("/test", HTTP_POST, []() {
    tehlike("ALARM TESTI");
    server.send(200, "text/plain", "Alarm testi aktif");
  });
server.on("/arizalar", HTTP_GET, []() {
  String html = "";

  for (int i = kayitSayisi - 1; i >= 0; i--) {
    html += "<div class='card' style='margin:10px 0'>";
    html += "<h3 style='color:#ff7777'>";
    html += kayitlar[i].sebep;
    html += "</h3>";

    html += "Kayit: ";
    html += String(toplamKayit - kayitSayisi + i + 1);
    html += "<br>Sistem suresi: ";
    html += String(kayitlar[i].zaman);
    html += " sn<br>Sicaklik: ";
    html += String(kayitlar[i].isi, 1);
    html += " C<br>Akim: ";
    html += String(kayitlar[i].akim, 1);
    html += " mA<br>Gerilim: ";
    html += String(kayitlar[i].volt, 2);
    html += " V<br>Guc: ";
    html += String(kayitlar[i].guc / 1000.0, 2);
    html += " W<br>Titresim: ";
    html += String(kayitlar[i].tit, 3);
    html += " m/s2</div>";
  }

  if (kayitSayisi == 0) {
    html = "Henuz ariza kaydi yok.";
  }

  server.send(200, "text/html", html);
});

server.on("/kayitsil", HTTP_POST, []() {

  kayitSayisi = 0;
  toplamKayit = 0;

  if (hafizaHazir) {
    hafiza.remove("arizalar");
    hafiza.putInt("kayit", 0);
    hafiza.putULong("toplam", 0);
  }

  server.send(200, "text/plain",
    "Kayitlar temizlendi");
});
server.on("/hiz", HTTP_POST, []() {

  if (!server.hasArg("deger")) {
    server.send(400, "text/plain", "Eksik deger");
    return;
  }

  motorHizi = constrain(
    server.arg("deger").toInt(), 0, 100
  );

  if (motorHizi == 0) {
    motorDurdur();
  } else if (motorAktif) {
    analogWrite(PWMA, motorHizi * 255 / 100);
  }

  server.send(200, "text/plain", "Hiz ayarlandi");
});

server.on("/yon", HTTP_POST, []() {

  if (motorAktif) {
    server.send(409, "text/plain",
      "Once motoru durdurun");
    return;
  }

  if (server.arg("deger") == "ileri") {
    ileriYon = true;
  } else if (server.arg("deger") == "geri") {
    ileriYon = false;
  } else {
    server.send(400, "text/plain", "Gecersiz yon");
    return;
  }

  server.send(200, "text/plain",
    ileriYon ? "Ileri yon secildi" : "Geri yon secildi");
});

server.on("/sure", HTTP_GET, []() {

  uint64_t saniye = calismaSuresi() / 1000;

  unsigned long saat = saniye / 3600;
  unsigned long dakika = (saniye % 3600) / 60;
  unsigned long sn = saniye % 60;

  char metin[40];

  snprintf(metin, sizeof(metin),
    "%02lu:%02lu:%02lu",
    saat, dakika, sn);

  server.send(200, "text/plain", metin);
});

server.on("/ayarlar", HTTP_GET, []() {

  String json = "{\"hiz\":";

  json += String(motorHizi);
  json += ",\"yon\":\"";
  json += ileriYon ? "ileri" : "geri";
  json += "\",\"hafiza\":";
  json += hafizaHazir ? "true" : "false";
  json += "}";

  server.send(200, "application/json", json);
});
  server.begin();

  Serial.println("WiFi hazir");
  Serial.println(WiFi.softAPIP());
}

// BASLANGIC
void setup() {
  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, LOW);
  pinMode(BUZZER_PIN, OUTPUT);
digitalWrite(BUZZER_PIN, LOW);

  pinMode(PWMA, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  motorDurdur();
  digitalWrite(LED_PIN, LOW);


  Serial.begin(115200);
  Wire.begin(21, 22);
  Wire.setTimeOut(20);

  if (!ina219.begin()) {
    Serial.println("INA219 HATASI");
    return;
  }

  if (!mpuBaslat()) {
    Serial.println("MPU6500 HATASI");
    return;
  }

  sensors.begin();

  if (sensors.getDeviceCount() == 0) {
    Serial.println("DS18B20 HATASI");
    return;
  }

  sensors.setResolution(11);
  sensors.setWaitForConversion(false);
  sensors.requestTemperatures();
  sonSicaklik = millis();

  if (!display.begin(
    SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED HATASI");
    return;
  }
hafizaHazir = hafiza.begin("motorV6", false);

if (hafizaHazir) {

  toplamSure = hafiza.getULong64("sure", 0);

  kayitSayisi = hafiza.getInt("kayit", 0);
  toplamKayit = hafiza.getULong("toplam", 0);

  if (kayitSayisi < 0 ||
      kayitSayisi > MAX_KAYIT ||
      toplamKayit < (unsigned long)kayitSayisi) {
    kayitSayisi = 0;
    toplamKayit = 0;
  }

  if (hafiza.getBytesLength("arizalar")
      == sizeof(kayitlar)) {

    hafiza.getBytes(
      "arizalar", kayitlar, sizeof(kayitlar)
    );

  } else {
    kayitSayisi = 0;
    toplamKayit = 0;
  }
} else {
  Serial.println("Kalici hafiza acilamadi!");
}
  wifiBaslat();
  sistemHazir = true;
}

// ANA PROGRAM
void loop() {

  if (motorAktif &&
      millis() - motorBaslangic >= MOTOR_SURESI) {
    motorDurdur();
  }

  // Telefon tamamen agdan ayrilirsa durdur
  if (motorAktif &&
      WiFi.softAPgetStationNum() == 0) {
    motorDurdur();
  }

  server.handleClient();

  if (!sistemHazir) {
    motorDurdur();
    delay(10);
    return;
  }

  while (Serial.available()) {
    char c = Serial.read();

    if (c == '1') motorCalistir();
    if (c == '0') motorDurdur();
    if (c == 'T' || c == 't')
      tehlike("ALARM TESTI");
    if (c == 'R' || c == 'r')
      alarmSifirla();
  }

  if (millis() - sonIvme >= 10) {
    sonIvme = millis();

    if (!titresimOku()) {
      tehlike("MPU HATASI");
      sistemHazir = false;
      ekranGuncelle();
      return;
    }
  }

  if (millis() - sonSicaklik >= 1000) {
    sonSicaklik = millis();

    float t = sensors.getTempCByIndex(0);

    if (t == DEVICE_DISCONNECTED_C ||
        !isfinite(t) || t < -55 || t > 125) {
      tehlike("ISI SENSOR HATA");
      sistemHazir = false;
      ekranGuncelle();
      return;
    }

    sicaklik = t;
    olcumHazir = true;
    sensors.requestTemperatures();
  }

  if (millis() - sonAkim >= 50) {
    sonAkim = millis();

    Wire.beginTransmission(0x40);

    if (Wire.endTransmission() != 0) {
      tehlike("INA219 HATASI");
      sistemHazir = false;
      ekranGuncelle();
      return;
    }

    gerilim = ina219.getBusVoltage_V();
    akim = ina219.getCurrent_mA();
    guc = ina219.getPower_mW();

    if (!isfinite(akim) ||
        !isfinite(gerilim)) {
      tehlike("OLCUM HATASI");
      sistemHazir = false;
      ekranGuncelle();
      return;
    }
  }

  durumKontrol();

  if (millis() - sonEkran >= 500) {
    sonEkran = millis();

    ekranGuncelle();

    Serial.print("Isi: ");
    Serial.print(sicaklik);
    Serial.print(" C | Akim: ");
    Serial.print(akim);
    Serial.print(" mA | Gerilim: ");
    Serial.print(gerilim);
    Serial.print(" V | Titresim: ");
    Serial.print(titresim, 3);
    Serial.print(" | DURUM: ");
    Serial.println(durum);
  }
}
void buzzerOn() {
  tone(BUZZER_PIN, 2500);
}

void buzzerOff() {
  noTone(BUZZER_PIN);
  digitalWrite(BUZZER_PIN, LOW);
}