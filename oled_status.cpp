// ============================================================
// OLED-Status (0,96" SSD1306 128x64, I2C 0x3C) + BOOT-Taste (GPIO0)
//
// Das OLED sieht man nur bei Inbetriebnahme/Wartung:
//  - Nach Kaltstart (Power-On/Reset) 60 s an, nach Timer-Wake bleibt es AUS
//    (Energie sparen, im Aktivmodus wacht das Board alle 60 s auf).
//  - Kurzer Druck auf BOOT: Display an (60 s) + Wach-Timer zurücksetzen.
//  - Langer Druck (>= 3 s): Aktivmodus -> täglicher Modus (wie Web-UI-Button).
// Hinweis: BOOT (GPIO0) beim Einschalten/Reset NICHT halten = Download-Modus.
// .cpp wegen Arduino-Autoprototyping (siehe CLAUDE.md).
// ============================================================

#include "config.h"

#ifdef BOARD_LILYGO_TCAM_S3

#include <WiFi.h>
#include <U8g2lib.h>

#define OLED_BOOT_BTN_PIN   0
#define OLED_ON_MS          60000UL
#define OLED_LONGPRESS_MS   3000UL

void getTimeString(char *buf, size_t len);   // time_manager.ino
void saveConfig();                           // nvs_manager.ino
void enterDeepSleep();                       // sleep_manager.ino

static U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
static bool          oledReady = false;
static bool          oledOn    = false;
static unsigned long oledOnUntil = 0;
static unsigned long lastDraw = 0;
static char          oledMsg[24] = "";

static void draw() {
  char line[32], t[32];
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);

  snprintf(line, sizeof(line), "Sopobihocam  %s", cfg.mode == 0 ? "TAEGLICH" : "AKTIV");
  u8g2.drawStr(0, 9, line);
  u8g2.drawHLine(0, 11, 128);

  if (apMode)                              snprintf(line, sizeof(line), "AP 192.168.4.1");
  else if (WiFi.status() == WL_CONNECTED)  snprintf(line, sizeof(line), "%s", WiFi.localIP().toString().c_str());
  else                                     snprintf(line, sizeof(line), "kein WiFi");
  u8g2.drawStr(0, 23, line);

  getTimeString(t, sizeof(t));
  u8g2.drawStr(0, 35, t);

  // Akkuspannung nur alle 10 s neu lesen (ohne Akku wartet pmuBatteryVoltage() bis zu 500 ms)
  static float v = 0; static unsigned long lastBatt = 0;
  if (lastBatt == 0 || millis() - lastBatt > 10000) { v = pmuBatteryVoltage(); lastBatt = millis(); }
  if (v < BATT_NO_BATTERY_V) {
    snprintf(line, sizeof(line), "Kein Akku (USB)%s", pmuVbusPresent() ? "" : "?");
  } else {
    snprintf(line, sizeof(line), "Akku %.2fV %d%% %s", v, pmuBatteryPercent(),
             pmuIsCharging() ? "lade" : (pmuVbusPresent() ? "voll" : "entl"));
  }
  u8g2.drawStr(0, 47, line);

  u8g2.drawStr(0, 62, oledMsg);
  u8g2.sendBuffer();
}

static void turnOn() {
  if (!oledReady) return;
  u8g2.setPowerSave(0);
  oledOn = true;
  oledOnUntil = millis() + OLED_ON_MS;
  draw();
  lastDraw = millis();
}

void oledOff() {
  if (!oledReady || !oledOn) return;
  u8g2.setPowerSave(1);   // Display-Off-Befehl (0xAE)
  oledOn = false;
}

void oledInit() {
  pinMode(OLED_BOOT_BTN_PIN, INPUT_PULLUP);
  // Wire läuft bereits auf SDA7/SCL6 (pmuInit); U8g2 nutzt dieselbe Instanz.
  oledReady = u8g2.begin();
  u8g2.setBusClock(400000);
  if (!oledReady) { logLine("[OLED] Init fehlgeschlagen\n"); return; }
  bool coldBoot = (esp_sleep_get_wakeup_cause() != ESP_SLEEP_WAKEUP_TIMER);
  if (coldBoot) turnOn(); else u8g2.setPowerSave(1);
}

void oledMessage(const char *msg) {
  strncpy(oledMsg, msg, sizeof(oledMsg) - 1);
  oledMsg[sizeof(oledMsg) - 1] = 0;
  if (oledOn) { draw(); lastDraw = millis(); }
}

// In loop() aufrufen
void oledService() {
  if (!oledReady) return;
  static unsigned long pressStart = 0;
  bool pressed = (digitalRead(OLED_BOOT_BTN_PIN) == LOW);

  if (pressed && pressStart == 0) {
    pressStart = millis();
    lastClientActivity = millis();      // Board bleibt wach
    turnOn();
  } else if (pressed && pressStart != 0 && millis() - pressStart >= OLED_LONGPRESS_MS) {
    pressStart = 0xFFFFFFFF;            // nur einmal auslösen, bis losgelassen
    if (cfg.mode == 1) {
      oledMessage("-> taeglicher Modus");
      logLine("[BTN] Langer Druck: Modus 1 -> 0\n");
      cfg.mode = 0;
      saveConfig();
      delay(1500);
      oledOff();
      enterDeepSleep();
    }
  } else if (!pressed) {
    pressStart = 0;
  }

  if (oledOn) {
    if (millis() > oledOnUntil) { oledOff(); return; }
    if (millis() - lastDraw >= 1000) { draw(); lastDraw = millis(); }
  }
}

#endif
