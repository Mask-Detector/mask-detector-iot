#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ==== KONFIGURASI WIFI ====
const char* ssid = "Sego Padang";
const char* password = "padang@280";

// ==== PIN RELAY, BUZZER & LED ====
#define RELAY_PIN 2
#define BUZZER_PIN 42
#define LED_MERAH 48
#define LED_HIJAU 45

// ==== OLED CONFIG ====
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SDA_PIN 21
#define SCL_PIN 47
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

bool relayState = false;
unsigned long relayOnTime = 0;

// ==== KONFIGURASI PIN KAMERA (ESP32-S3-CAM) ====
#define PWDN_GPIO_NUM    -1
#define RESET_GPIO_NUM   -1
#define XCLK_GPIO_NUM    15
#define SIOD_GPIO_NUM    4
#define SIOC_GPIO_NUM    5

#define Y9_GPIO_NUM      16
#define Y8_GPIO_NUM      17
#define Y7_GPIO_NUM      18
#define Y6_GPIO_NUM      12
#define Y5_GPIO_NUM      10
#define Y4_GPIO_NUM      8
#define Y3_GPIO_NUM      9
#define Y2_GPIO_NUM      11
#define VSYNC_GPIO_NUM   6
#define HREF_GPIO_NUM    7
#define PCLK_GPIO_NUM    13

WebServer server(80);

// ==== FUNGSI OLED CENTER ====
void tampilOLED(const char* teks1, const char* teks2) {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);

  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(teks1, 0, 0, &x1, &y1, &w, &h);
  int totalH = h;
  display.getTextBounds(teks2, 0, 0, &x1, &y1, &w, &h);
  totalH += h + 6;
  int startY = (SCREEN_HEIGHT - totalH) / 2;

  display.getTextBounds(teks1, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, startY);
  display.println(teks1);
  display.getTextBounds(teks2, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, startY + h + 6);
  display.println(teks2);
  display.display();
}

// ==== SPLASH SCREEN ====
void splashScreen() {
  const char* line1 = "Mask";
  const char* line2 = "Detection";
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);

  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds((char*)line1, 0, 0, &x1, &y1, &w, &h);
  int totalH = h * 2 + 6;
  int startY = (SCREEN_HEIGHT - totalH) / 2;

  for (int i = 0; i <= 255; i += 15) {
    display.clearDisplay();
    display.setCursor((SCREEN_WIDTH - w) / 2, startY);
    display.println(line1);
    display.getTextBounds((char*)line2, 0, 0, &x1, &y1, &w, &h);
    display.setCursor((SCREEN_WIDTH - w) / 2, startY + h + 6);
    display.println(line2);
    display.display();
    delay(50);
  }

  tone(BUZZER_PIN, 1500, 150);
  delay(200);
  tone(BUZZER_PIN, 1800, 150);
  delay(200);
  noTone(BUZZER_PIN);
  delay(1000);
}

// ==== ANIMASI WIFI CONNECT ====
void animasiWiFi() {
  int titik = 0;
  while (WiFi.status() != WL_CONNECTED) {
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(10, 20);
    display.print("WiFi");
    display.setTextSize(1);
    display.setCursor(10, 45);
    display.print("Connecting");
    for (int i = 0; i < titik; i++) display.print(".");
    display.display();
    titik = (titik + 1) % 4;
    delay(500);
  }
}

// ==== TAMPIL IP ====
void tampilIP(const String& ip) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 10);
  display.println("WiFi Connected!");
  display.setCursor(0, 25);
  display.println("IP Address:");
  display.setCursor(0, 40);
  display.println(ip);
  display.display();

  tone(BUZZER_PIN, 2000, 150);
  delay(200);
  noTone(BUZZER_PIN);
  delay(2500);
}

// ==== SNAPSHOT HANDLER ====
void handle_capture() {
  camera_fb_t * fb = esp_camera_fb_get();
  if (!fb) {
    server.send(500, "text/plain", "Camera capture failed");
    return;
  }
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.setContentLength(fb->len);
  server.send(200, "image/jpeg", "");
  WiFiClient client = server.client();
  client.write(fb->buf, fb->len);
  esp_camera_fb_return(fb);
}

// ==== RELAY HANDLER ====
void handle_relay() {
  if (server.hasArg("state")) {
    String state = server.arg("state");
    if (state == "on") {
      digitalWrite(RELAY_PIN, HIGH);
      digitalWrite(LED_HIJAU, LOW);
      digitalWrite(LED_MERAH, HIGH);
      relayState = true;
      relayOnTime = millis();

      tone(BUZZER_PIN, 2000, 200);
      delay(250);
      tone(BUZZER_PIN, 1500, 150);
      delay(200);
      noTone(BUZZER_PIN);

      tampilOLED("Pintu", "Terbuka");
      server.send(200, "text/plain", "Relay ON (auto off 5s)");
    } else {
      server.send(400, "text/plain", "Gunakan hanya state=on");
    }
  } else {
    server.send(200, "text/plain", relayState ? "Relay ON" : "Relay OFF");
  }
}

// ==== SETUP ====
void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_MERAH, OUTPUT);
  pinMode(LED_HIJAU, OUTPUT);

  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(LED_MERAH, LOW);
  digitalWrite(LED_HIJAU, HIGH);
  noTone(BUZZER_PIN);

  // OLED
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
  delay(800); // delay supaya power stabil
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED gagal ditemukan!"));
  }

  splashScreen();

  // WiFi
  WiFi.begin(ssid, password);
  animasiWiFi();
  Serial.print("\nWiFi connected: ");
  Serial.println(WiFi.localIP());
  tampilIP(WiFi.localIP().toString());

  // ==== KAMERA (dengan config terbaru) ====
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;  // kamera butuh 20 MHz
  config.pixel_format = PIXFORMAT_JPEG;

  if (psramFound()) {
    config.frame_size = FRAMESIZE_VGA;
    config.jpeg_quality = 10;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  delay(500);
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("❌ Kamera gagal diinisialisasi, error 0x%x\n", err);
    tampilOLED("Kamera", "Error!");
  } else {
    Serial.println("✅ Kamera berhasil diinisialisasi!");
    tampilOLED("Kamera", "OK!");
  }

  server.on("/capture", HTTP_GET, handle_capture);
  server.on("/relay", HTTP_GET, handle_relay);
  server.begin();

  tampilOLED("Pintu", "Terkunci");
  Serial.println("Server HTTP berjalan.");
}

// ==== LOOP ====
void loop() {
  server.handleClient();

  if (relayState && millis() - relayOnTime >= 5000) {
    digitalWrite(RELAY_PIN, LOW);
    digitalWrite(LED_HIJAU, HIGH);
    digitalWrite(LED_MERAH, LOW);
    relayState = false;
    tampilOLED("Pintu", "Terkunci");
    Serial.println("Relay otomatis OFF setelah 5 detik");
  }
}
