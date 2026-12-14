#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// =====================================
// PIN ESP32
// =====================================
#define SENSOR_IR 27
#define BUZZER 25
#define TRIG 18
#define ECHO 19

LiquidCrystal_I2C lcd(0x27, 16, 2);

// =====================================
// WIFI
// =====================================
const char* ssid = "Realme";
const char* password = "12345678";

// =====================================
// TELEGRAM
// =====================================
#define BOT_TOKEN  "9297249718:AAFykF-TatEJnPerk8tZTDB3d8JPg7cKESU"
#define CHAT_ID "1922683638"

WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

// =====================================
// PENGATURAN SISTEM
// =====================================
const float panjangMobil = 0.50;
const float batasKecepatan = 50.0;
const float batasJarak = 50.0;

unsigned long waktuMulai = 0;
unsigned long waktuSelesai = 0;

bool mobilTerdeteksi = false;
bool notifJarakTerkirim = false;

unsigned long waktuTerakhirTerdeteksi = 0;
unsigned long waktuBacaJarak = 0;
unsigned long waktuBuzzerSelesai = 0;

// JARAK YANG DISIMPAN
float jarakTerakhir = -1;
float jarakSaatMulaiIR = -1;

// =====================================
// MEMBACA JARAK ULTRASONIK
// =====================================
float bacaJarak() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  unsigned long durasi = pulseIn(ECHO, HIGH, 15000);

  if (durasi == 0) {
    return -1;
  }

  return durasi * 0.0343 / 2;
}

// =====================================
// NOTIFIKASI MOBIL TERDETEKSI
// =====================================
void kirimNotifMobil(float jarak) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi terputus!");
    return;
  }

  String pesan = "MOBIL TERDETEKSI!\n\n";
  pesan += "Terdapat mobil di area pemantauan.\n\n";
  pesan += "Jarak mobil: " + String((int)jarak) + " cm\n";
  pesan += "Status: MENDEKATI LOKASI\n";
  pesan += "Titik pemantauan: Area sensor\n\n";
  pesan += "Mohon berhati-hati!";

  if (bot.sendMessage(CHAT_ID, pesan, "")) {
    Serial.println("Notifikasi jarak terkirim!");
  } else {
    Serial.println("Gagal mengirim notifikasi jarak!");
  }
}

// =====================================
// NOTIFIKASI KECEPATAN BERLEBIH
// =====================================
void kirimNotifKecepatan(int kecepatan, float jarak) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi terputus!");
    return;
  }

  String pesan = "PERINGATAN KECEPATAN!\n\n";
  pesan += "Kecepatan mobil: ";
  pesan += String(kecepatan);
  pesan += " km/jam\n";

  pesan += "Batas kecepatan: 50 km/jam\n";

  if (jarak >= 0) {
    pesan += "Jarak objek: ";
    pesan += String((int)jarak);
    pesan += " cm\n";
  } else {
    pesan += "Jarak objek: Tidak terbaca\n";
  }

  pesan += "\nSTATUS: BAHAYA!\n";
  pesan += "Kecepatan melebihi batas!";

  if (bot.sendMessage(CHAT_ID, pesan, "")) {
    Serial.println("Notifikasi kecepatan terkirim!");
  } else {
    Serial.println("Gagal mengirim notifikasi kecepatan!");
  }
}

// =====================================
// KONEKSI WIFI
// =====================================
void koneksiWiFi() {
  WiFi.begin(ssid, password);

  Serial.print("Menghubungkan WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi terhubung!");
  Serial.println(WiFi.localIP());
}

// =====================================
// SETUP
// =====================================
void setup() {
  Serial.begin(115200);

  pinMode(SENSOR_IR, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  digitalWrite(TRIG, LOW);
  digitalWrite(BUZZER, LOW);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("SMART VEHICLE");
  lcd.setCursor(0, 1);
  lcd.print("Monitoring");

  Serial.println("==============================");
  Serial.println(" SMART VEHICLE MONITORING");
  Serial.println("==============================");

  koneksiWiFi();
  client.setInsecure();

  Serial.println("Menguji koneksi Telegram...");

  if (bot.sendMessage(
        CHAT_ID,
        "Sistem Smart Vehicle Monitoring aktif!",
        "")) {
    Serial.println("Telegram berhasil terhubung!");
  } else {
    Serial.println("Telegram gagal terhubung!");
  }

  lcd.clear();
  lcd.print("Menunggu Mobil");

  Serial.println("Sistem siap digunakan!");
  Serial.println("Jarak deteksi: 50 cm");
  Serial.println("Batas kecepatan: 50 km/jam");
}

// =====================================
// LOOP UTAMA
// =====================================
void loop() {
  unsigned long sekarang = millis();

  // ===================================
  // 1. DETEKSI JARAK ULTRASONIK
  // ===================================
  if (!mobilTerdeteksi &&
      sekarang - waktuBacaJarak >= 150) {

    waktuBacaJarak = sekarang;

    float jarak = bacaJarak();

    // Simpan hasil pembacaan ultrasonik
    if (jarak > 0) {
      jarakTerakhir = jarak;
    }

    if (jarak > 0 && jarak <= batasJarak) {

      waktuTerakhirTerdeteksi = millis();

      if (!notifJarakTerkirim) {

        Serial.println();
        Serial.println("MOBIL TERDETEKSI!");

        Serial.print("Jarak: ");
        Serial.print((int)jarak);
        Serial.println(" cm");

        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Mobil Mendekat");

        lcd.setCursor(0, 1);
        lcd.print("Jarak:");
        lcd.print((int)jarak);
        lcd.print(" cm");

        kirimNotifMobil(jarak);

        notifJarakTerkirim = true;
      }

    } else if (jarak > 60) {

      notifJarakTerkirim = false;

    } else if (jarak < 0 &&
               millis() - waktuTerakhirTerdeteksi > 500) {

      notifJarakTerkirim = false;
    }
  }

  // ===================================
  // 2. DETEKSI KECEPATAN DENGAN IR
  // ===================================
  int kondisiSensor = digitalRead(SENSOR_IR);

  // Mobil mulai melewati sensor
  if (kondisiSensor == LOW && !mobilTerdeteksi) {

    waktuMulai = micros();
    mobilTerdeteksi = true;

    // SIMPAN JARAK SAAT IR MULAI AKTIF
    jarakSaatMulaiIR = jarakTerakhir;

    Serial.println();
    Serial.println("MOBIL TERDETEKSI SENSOR IR!");

    Serial.print("Jarak saat IR aktif: ");
    Serial.print(jarakSaatMulaiIR);
    Serial.println(" cm");

    lcd.clear();
    lcd.print("Mengukur Speed");
  }

  // ===================================
  // 3. MOBIL SELESAI MELEWATI SENSOR
  // ===================================
  if (kondisiSensor == HIGH && mobilTerdeteksi) {

    waktuSelesai = micros();

    float waktuDeteksi =
      (waktuSelesai - waktuMulai) / 1000000.0;

    if (waktuDeteksi > 0) {

      float kecepatan =
        (panjangMobil / waktuDeteksi) * 3.6;

      int kecepatanBulat = (int)kecepatan;

      Serial.println("------------------------------");

      Serial.print("Waktu deteksi: ");
      Serial.print(waktuDeteksi, 4);
      Serial.println(" detik");

      Serial.print("Kecepatan: ");
      Serial.print(kecepatanBulat);
      Serial.println(" km/jam");

      Serial.print("Jarak saat IR aktif: ");
      Serial.print(jarakSaatMulaiIR);
      Serial.println(" cm");

      // =================================
      // 4. PEMERIKSAAN BATAS KECEPATAN
      // =================================
      if (kecepatan > batasKecepatan) {

        Serial.println("STATUS: BAHAYA!");
        Serial.println("BUZZER AKTIF!");

        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("BAHAYA!");

        lcd.setCursor(0, 1);
        lcd.print("Speed:");
        lcd.print(kecepatanBulat);
        lcd.print(" km/j");

        // BUZZER AKTIF 2 DETIK
        tone(BUZZER, 2000);
        waktuBuzzerSelesai = millis() + 2000;

        // KIRIM JARAK YANG SUDAH DISIMPAN
        kirimNotifKecepatan(
          kecepatanBulat,
          jarakSaatMulaiIR
        );

      } else {

        Serial.println("STATUS: NORMAL");

        noTone(BUZZER);

        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("STATUS: NORMAL");

        lcd.setCursor(0, 1);
        lcd.print("Speed:");
        lcd.print(kecepatanBulat);
        lcd.print(" km/j");
      }

      delay(2000);
    }

    mobilTerdeteksi = false;

    Serial.println("Menunggu mobil berikutnya...");
  }

  // ===================================
  // 5. MEMATIKAN BUZZER OTOMATIS
  // ===================================
  if (waktuBuzzerSelesai > 0 &&
      (long)(millis() - waktuBuzzerSelesai) >= 0) {

    noTone(BUZZER);
    waktuBuzzerSelesai = 0;
  }
}
