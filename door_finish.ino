#include <ESP32Servo.h>

#define BLYNK_PRINT Serial
#define BLYNK_TEMPLATE_ID "TMPL670Hq-iL2"
#define BLYNK_TEMPLATE_NAME "iSurf Automatic Door"
#define BLYNK_AUTH_TOKEN "Fgn0Qi1cbMKzfWNfC67jr34rj1Lk3fM9"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <WidgetTerminal.h>
#include <time.h>

// =========================
// WIFI
// =========================
char ssid[] = "naiwony";
char pass[] = "ilavwony";

// =========================
// NTP (WIB)
// =========================
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 7 * 3600;
const int daylightOffset_sec = 0;

// =========================
// PIN
// =========================
#define TRIG_PIN    12
#define ECHO_PIN    27
#define BUZZER_PIN  21
#define SERVO_PIN   13

// =========================
// OBJECT
// =========================
Servo servoMotor;
WidgetTerminal terminal(V2);

// =========================
// VARIABLE
// =========================
long duration;
int distance;

bool doorOpen = false;
bool lastDoorState = false;

// FIX: Pisahkan flag alarm dari lastBuzz
bool alarmActive = false;
unsigned long lastBuzz = 0;
const int alarmDuration = 500; // Durasi bunyi & nyala lampu Blynk (ms)

// =========================
// FUNCTION TIME
// =========================
String getTimeNow() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return "Time Error";
  }
  char buffer[30];
  strftime(buffer, sizeof(buffer), "%H:%M:%S", &timeinfo);
  return String(buffer);
}

// =========================
// SETUP
// =========================
void setup() {
  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  servoMotor.setPeriodHertz(50);
  servoMotor.attach(SERVO_PIN, 500, 2400);
  servoMotor.write(0);

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  terminal.println("=== SYSTEM START ===");
  terminal.flush();
}

// =========================
// LOOP
// =========================
void loop() {
  Blynk.run();

  // --- Pembacaan Sensor ---
  // FIX: Reset distance setiap loop agar nilai lama tidak bocor
  distance = 0;

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration != 0) {
    distance = duration * 0.034 / 2;
    // jika jarak terlalu jauh dianggap tidak ada objek
  if (distance > 400) {
    distance = 0;
  }

  Blynk.virtualWrite(V0, distance);
} else {
  distance = 0;
}

  // --- Logika Utama ---
  if (distance >=2  && distance < 20) {

    // Buka pintu jika sebelumnya tertutup
    if (!doorOpen) {
      servoMotor.write(90);
      delay(300);
      doorOpen = true;

      // Trigger Alarm INSTAN saat pertama terdeteksi
      // tone(BUZZER_PIN, 1000);
      Blynk.virtualWrite(V1, 1);
      lastBuzz = millis();
      alarmActive = true; // FIX: set flag alarm aktif
    }

    // Ulangi alarm setiap 3 detik jika tetap terhalang
    // FIX: cek alarmActive agar tidak langsung trigger lagi saat alarm baru saja mati
    if (millis() - lastBuzz > 200) {
      tone(BUZZER_PIN, 1000);
      Blynk.virtualWrite(V1, 1);
      lastBuzz = millis();
      alarmActive = true; // FIX: set flag alarm aktif
    }

  } else {
    // Tutup pintu jika sebelumnya terbuka
    if (doorOpen) {
      servoMotor.write(0);
      delay(300);
      doorOpen = false;

      // FIX: Matikan alarm + reset semua flag saat pintu tertutup
      noTone(BUZZER_PIN);
      Blynk.virtualWrite(V1, 0);
      alarmActive = false;
      lastBuzz = 0;
    }
  }

  // --- SINKRONISASI MATI ALARM ---
  // FIX: Gunakan flag alarmActive agar hanya jalan saat alarm benar-benar menyala
  if (alarmActive && millis() - lastBuzz > alarmDuration) {
    noTone(BUZZER_PIN);
    Blynk.virtualWrite(V1, 0);
    alarmActive = false; // FIX: reset flag setelah alarm dimatikan
  }

  // --- Log Terminal ---
  if (doorOpen != lastDoorState) {
    String waktu = getTimeNow();
    if (doorOpen) {
      terminal.println("PINTU TERBUKA [" + waktu + "]");
    } else {
      terminal.println("PINTU TERTUTUP [" + waktu + "]");
    }
    terminal.flush();
    lastDoorState = doorOpen;
  }

  delay(20);
}