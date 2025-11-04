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
#define OLED_RESET    -1
#define SDA_PIN 21
#define SCL_PIN 47
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

bool relayState = false;
unsigned long relayOnTime = 0;

// ==== KONFIGURASI PIN CAMERA (ESP32-S3-CAM / EYE) ====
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

// ==== FUNGSI TAMPIL OLED ====
void tampilOLED(const char* teks1, const char* teks2) {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);

  int16_t x1, y1;
  uint16_t w, h;

  // hitung lebar teks
  display.getTextBounds(teks1, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 10);  // center horizontal, agak ke bawah
  display.println(teks1);

  display.getTextBounds(teks2, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 35);  // baris kedua
  display.println(teks2);

  display.display();
}

// ==== FUNGSI SNAPSHOT ====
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

// ==== FUNGSI RELAY ====
void handle_relay() {
  if (server.hasArg("state")) {
    String state = server.arg("state");
    if (state == "on") {
      digitalWrite(RELAY_PIN, HIGH);    // Relay ON
      digitalWrite(LED_HIJAU, LOW);     // Hijau ON (common anode → aktif low)
      digitalWrite(LED_MERAH, HIGH);    // Merah OFF
      relayState = true;
      relayOnTime = millis();

      // buzzer "success"
      tone(BUZZER_PIN, 2000, 200);
      delay(250);
      tone(BUZZER_PIN, 1500, 150);
      delay(200);
      noTone(BUZZER_PIN);

      // tampilkan OLED
      tampilOLED("Pintu", "Terbuka");

      server.send(200, "text/plain", "Relay ON (auto off 5s)");
    } else {
      server.send(400, "text/plain", "Gunakan hanya state=on, relay auto-off setelah 5s");
    }
  } else {
    server.send(200, "text/plain", relayState ? "Relay ON" : "Relay OFF");
  }
}

// ==== SETUP ====
void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_MERAH, OUTPUT);
  pinMode(LED_HIJAU, OUTPUT);

  digitalWrite(RELAY_PIN, LOW);   // default relay off
  digitalWrite(LED_MERAH, LOW);   // Merah ON (pintu terkunci)
  digitalWrite(LED_HIJAU, HIGH);  // Hijau OFF
  noTone(BUZZER_PIN);

  // OLED init
  Wire.begin(SDA_PIN, SCL_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED gagal ditemukan!"));
    for (;;);
  }
  tampilOLED("Pintu", "Terkunci");

  // WiFi
  WiFi.begin(ssid, password);
  Serial.print("Menghubungkan ke WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi tersambung!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // kamera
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
  config.xclk_freq_hz = 20000000;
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

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Kamera gagal diinisialisasi, error 0x%x", err);
    return;
  }

  server.on("/capture", HTTP_GET, handle_capture);
  server.on("/relay", HTTP_GET, handle_relay);
  server.begin();

  Serial.println("Server HTTP berjalan.");
}

// ==== LOOP ====
void loop() {
  server.handleClient();

  // auto OFF relay setelah 5 detik
  if (relayState && millis() - relayOnTime >= 5000) {
    digitalWrite(RELAY_PIN, LOW);
    digitalWrite(LED_HIJAU, HIGH);  // Hijau OFF
    digitalWrite(LED_MERAH, LOW);   // Merah ON
    relayState = false;

    tampilOLED("Pintu", "Terkunci");

    Serial.println("Relay otomatis OFF setelah 5 detik");
  }
}
