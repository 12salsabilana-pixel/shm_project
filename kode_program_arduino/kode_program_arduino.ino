#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <MPU6050.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ===== DS18B20 =====
#define ONE_WIRE_BUS 4
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// ===== MPU6050 =====
MPU6050 mpu;
bool mpuReady = false;

// ===== HEART RATE =====
#define HEART_PIN   A0
#define THRESHOLD   550
int  nilaiLama   = 0;
int  hitungDetak = 0;
int  bpm         = 0;
unsigned long waktuMulai = 0;

// ===== OLED =====
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
bool oledReady = false;

// ===== BUZZER =====
#define BUZZER_PIN 7
bool buzzerState = false;

// ===== VARIABEL SENSOR =====
float tempC  = 0.0;
float motion = 0.0;
int16_t ax = 0, ay = 0, az = 0;
int16_t gx = 0, gy = 0, gz = 0;

// ===== SETUP =====
void setup() {
  Serial.begin(9600);
  Wire.begin();

  // Buzzer
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // DS18B20
  sensors.begin();

  // MPU6050
  mpu.initialize();
  if (mpu.testConnection()) {
    mpuReady = true;
  } else {
    Serial.println("MPU6050 tidak ditemukan!");
  }

  // OLED
  if (display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    oledReady = true;
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(20, 25);
    display.println("System Ready!");
    display.display();
    delay(1000);
  } else {
    Serial.println("OLED tidak ditemukan!");
  }

  waktuMulai = millis();
  Serial.println("System Ready!");
}

// ===== LOOP =====
void loop() {

  // ===== BACA DS18B20 =====
  sensors.requestTemperatures();
  float rawTemp = sensors.getTempCByIndex(0);

  // FIX: validasi jika sensor lepas/error
  if (rawTemp == DEVICE_DISCONNECTED_C || rawTemp < -50.0 || rawTemp > 80.0) {
    tempC = 0.0; // fallback nilai aman
  } else {
    tempC = rawTemp;
  }

  // ===== BACA MPU6050 =====
  if (mpuReady) {
    mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

    // FIX: cast ke long sebelum perkalian untuk cegah overflow int16_t
    long ax_l = (long)ax;
    long ay_l = (long)ay;
    long az_l = (long)az;
    motion = sqrt(ax_l * ax_l + ay_l * ay_l + az_l * az_l) / 16384.0;

    // FIX: batasi nilai motion agar tidak tidak realistis
    if (motion > 10.0) motion = 10.0;
  } else {
    ax = ay = az = 0;
    motion = 0.0;
  }

  // ===== BACA HEART RATE =====
  int nilai = analogRead(HEART_PIN);

  // Deteksi rising edge (detak)
  if (nilai > THRESHOLD && nilaiLama <= THRESHOLD) {
    hitungDetak++;
  }
  nilaiLama = nilai;

  // Hitung BPM setiap 10 detik
  if (millis() - waktuMulai >= 10000) {
    int rawBpm = hitungDetak * 6;

    // FIX: validasi nilai BPM realistis (30-250 BPM)
    if (rawBpm >= 30 && rawBpm <= 250) {
      bpm = rawBpm;
    } else {
      bpm = 0; // nilai tidak realistis, reset ke 0
    }

    hitungDetak = 0;
    waktuMulai  = millis();
  }

  // ===== BUZZER OTOMATIS =====
  // Hanya bunyi jika tempC valid (> 0) dan melebihi threshold
  if ((tempC > 37.5 && tempC > 0) || (bpm > 100 && bpm > 0)) {
    buzzerState = true;
    digitalWrite(BUZZER_PIN, HIGH);
  } else {
    buzzerState = false;
    digitalWrite(BUZZER_PIN, LOW);
  }

  // ===== OLED DISPLAY =====
  if (oledReady) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);

    display.setCursor(15, 0);
    display.println("Health Monitor");
    display.drawLine(0, 10, 128, 10, WHITE);

    // Suhu
    display.setCursor(0, 14);
    display.print("Suhu: ");
    if (tempC > 0) {
      display.print(tempC, 1);
      display.println(" C");
    } else {
      display.println("-- C");
    }

    // BPM
    display.setCursor(0, 28);
    display.print("BPM : ");
    display.println(bpm > 0 ? bpm : 0);

    // Gerak
    display.setCursor(0, 42);
    display.print("Gerak: ");
    display.print(motion, 2);
    display.println(" g");

    // Status
    display.setCursor(0, 54);
    if (tempC > 37.5 && tempC > 0) {
      display.println("! DEMAM !");
    } else if (bpm > 100 && bpm > 0) {
      display.println("! BPM TINGGI !");
    } else {
      display.println("Status: Normal");
    }

    display.display();
  }

  // ===== KIRIM JSON VIA SERIAL =====
  Serial.print("{\"temperature\":");
  Serial.print(tempC, 1);
  Serial.print(",\"bpm\":");
  Serial.print(bpm);
  Serial.print(",\"motion\":");
  Serial.print(motion, 2);
  Serial.print(",\"ax\":");
  Serial.print(ax);
  Serial.print(",\"ay\":");
  Serial.print(ay);
  Serial.print(",\"az\":");
  Serial.print(az);
  Serial.print(",\"buzzer\":\"");
  Serial.print(buzzerState ? "ON" : "OFF");
  Serial.println("\"}");

  delay(500);
}
