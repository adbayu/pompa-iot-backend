// ESP32 - Relay pompa: logika ON/OFF saja + koneksi WiFi.
// Fitur lain (timer, jadwal, dll.) diatur dari backend.
//
// Perintah Serial (115200), diakhiri newline:
//   on | off | toggle | status | wifi
// Balasan:
//   [POMPA] ON (<sumber>)  / [POMPA] OFF (<sumber>)   -> setiap kali status di-set
//   [STATUS] ON / [STATUS] OFF                        -> jawaban perintah status
//   [WIFI] ...                                        -> perubahan/status WiFi
// Tombol BOOT (GPIO0) = toggle manual di lokasi.
//
// WiFi: mencoba SSID di secrets.h berurutan. Kalau semua gagal, ESP32 menyalakan hotspot
// "ALAT BELUM CONNECT" (terbuka, 192.168.4.1) dan tetap mencoba ulang tiap RETRY_MS.
// Begitu tersambung, hotspot dimatikan. Kontrol pompa lewat serial tetap jalan selama proses ini.

#include <Arduino.h>
#include <WiFi.h>
#include "secrets.h"  // salin dari secrets.example.h

const int  RELAY_PIN        = 26;
const bool RELAY_ACTIVE_LOW = true; // modul ini aktif LOW: IN=LOW -> relay ON (LED D1 nyala, COM-NO tersambung)
const int  BUTTON_PIN       = 0;    // tombol BOOT
const int  LED_PIN          = 2;    // LED onboard = indikator pompa
const unsigned long DEBOUNCE_MS = 50;

const char *AP_SSID = "ALAT BELUM CONNECT";
const unsigned long CONNECT_TIMEOUT_MS = 12000; // waktu tunggu per SSID
const unsigned long RETRY_MS = 30000;           // jeda sebelum mencoba ulang semua SSID
const size_t WIFI_COUNT = sizeof(WIFI_CREDS) / sizeof(WIFI_CREDS[0]);

bool pumpOn = false;
int lastBtnReading = HIGH, btnState = HIGH;
unsigned long lastDebounce = 0;

enum WifiState { W_TRYING, W_WAIT_RETRY, W_CONNECTED };
WifiState wifiState = W_TRYING;
size_t wifiIdx = 0;
unsigned long wifiT0 = 0;
bool apOn = false;

// ---------- Pompa ----------
void setPump(bool on, const char *source) {
  pumpOn = on;
  digitalWrite(RELAY_PIN, (on ^ RELAY_ACTIVE_LOW) ? HIGH : LOW);
  digitalWrite(LED_PIN, on ? HIGH : LOW);
  Serial.printf("[POMPA] %s (%s)\n", on ? "ON" : "OFF", source);
}

// ---------- WiFi ----------
void printWifi() {
  if (wifiState == W_CONNECTED)
    Serial.printf("[WIFI] TERHUBUNG %s %s rssi=%d\n", WiFi.SSID().c_str(),
                  WiFi.localIP().toString().c_str(), WiFi.RSSI());
  else if (apOn)
    Serial.printf("[WIFI] HOTSPOT \"%s\" %s (masih mencoba ulang)\n", AP_SSID,
                  WiFi.softAPIP().toString().c_str());
  else
    Serial.println("[WIFI] MENCOBA");
}

void tryWifi(size_t idx) {
  wifiIdx = idx;
  wifiT0 = millis();
  wifiState = W_TRYING;
  WiFi.disconnect(false, false);
  WiFi.begin(WIFI_CREDS[idx].ssid, WIFI_CREDS[idx].pass);
  Serial.printf("[WIFI] MENCOBA %s\n", WIFI_CREDS[idx].ssid);
}

void startAp() {
  if (apOn) return;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID);
  apOn = true;
  Serial.printf("[WIFI] HOTSPOT \"%s\" %s\n", AP_SSID, WiFi.softAPIP().toString().c_str());
}

void stopAp() {
  if (!apOn) return;
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apOn = false;
  Serial.println("[WIFI] HOTSPOT MATI");
}

void handleWifi() {
  switch (wifiState) {
    case W_TRYING:
      if (WiFi.status() == WL_CONNECTED) {
        wifiState = W_CONNECTED;
        stopAp();
        printWifi();
      } else if (millis() - wifiT0 > CONNECT_TIMEOUT_MS) {
        Serial.printf("[WIFI] GAGAL %s\n", WIFI_CREDS[wifiIdx].ssid);
        if (wifiIdx + 1 < WIFI_COUNT) {
          tryWifi(wifiIdx + 1);
        } else {
          startAp();
          WiFi.disconnect(false, false);
          wifiState = W_WAIT_RETRY;
          wifiT0 = millis();
        }
      }
      break;
    case W_WAIT_RETRY:
      if (millis() - wifiT0 > RETRY_MS) tryWifi(0);
      break;
    case W_CONNECTED:
      if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[WIFI] TERPUTUS");
        tryWifi(0);
      }
      break;
  }
}

// ---------- Input ----------
void handleSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  cmd.toLowerCase();
  if (cmd == "on")          setPump(true, "serial");
  else if (cmd == "off")    setPump(false, "serial");
  else if (cmd == "toggle") setPump(!pumpOn, "serial");
  else if (cmd == "status") Serial.println(pumpOn ? "[STATUS] ON" : "[STATUS] OFF");
  else if (cmd == "wifi")   printWifi();
  else if (cmd.length())    Serial.println("[ERR] perintah: on | off | toggle | status | wifi");
}

void handleButton() {
  int reading = digitalRead(BUTTON_PIN);
  if (reading != lastBtnReading) lastDebounce = millis();
  if (millis() - lastDebounce > DEBOUNCE_MS && reading != btnState) {
    btnState = reading;
    if (btnState == LOW) setPump(!pumpOn, "tombol");
  }
  lastBtnReading = reading;
}

void setup() {
  // Level OFF dipasang sebelum pin jadi output, supaya relay tidak klik saat boot
  digitalWrite(RELAY_PIN, RELAY_ACTIVE_LOW ? HIGH : LOW);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  Serial.begin(115200);
  delay(200);
  setPump(false, "boot");

  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);  // reconnect diatur sendiri di handleWifi()
  WiFi.mode(WIFI_STA);
  tryWifi(0);
}

void loop() {
  handleSerial();
  handleButton();
  handleWifi();
}
