// ESP32 - Relay pompa: logika ON/OFF saja.
// Fitur lain (timer, jadwal, dll.) diatur dari backend.
//
// Perintah Serial (115200), diakhiri newline:
//   on | off | toggle | status
// Balasan:
//   [POMPA] ON (<sumber>)  / [POMPA] OFF (<sumber>)   -> setiap kali status berubah
//   [STATUS] ON / [STATUS] OFF                        -> jawaban perintah status
// Tombol BOOT (GPIO0) = toggle manual di lokasi.

#include <Arduino.h>

const int  RELAY_PIN        = 26;
const bool RELAY_ACTIVE_LOW = true; // modul ini aktif LOW: IN=LOW -> relay ON (LED D1 nyala, COM-NO tersambung)
const int  BUTTON_PIN       = 0;    // tombol BOOT
const int  LED_PIN          = 2;    // LED onboard = indikator pompa
const unsigned long DEBOUNCE_MS = 50;

bool pumpOn = false;
int lastBtnReading = HIGH, btnState = HIGH;
unsigned long lastDebounce = 0;

void setPump(bool on, const char *source) {
  pumpOn = on;
  digitalWrite(RELAY_PIN, (on ^ RELAY_ACTIVE_LOW) ? HIGH : LOW);
  digitalWrite(LED_PIN, on ? HIGH : LOW);
  Serial.printf("[POMPA] %s (%s)\n", on ? "ON" : "OFF", source);
}

void handleSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  cmd.toLowerCase();
  if (cmd == "on")          setPump(true, "serial");
  else if (cmd == "off")    setPump(false, "serial");
  else if (cmd == "toggle") setPump(!pumpOn, "serial");
  else if (cmd == "status") Serial.println(pumpOn ? "[STATUS] ON" : "[STATUS] OFF");
  else if (cmd.length())    Serial.println("[ERR] perintah: on | off | toggle | status");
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
}

void loop() {
  handleSerial();
  handleButton();
}
