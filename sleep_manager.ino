// ============================================================
// Sleep-Manager – Timer-basierter Deep Sleep
// ============================================================

#include <time.h>
#ifdef WAKE_BTN_PIN
#include <driver/rtc_io.h>

// Für die Zeitkorrektur nach vorzeitigem Wecken per Taster
RTC_DATA_ATTR time_t   rtc_sleep_started = 0;  // Systemzeit beim Einschlafen (läuft im Sleep weiter)
RTC_DATA_ATTR uint32_t rtc_sleep_planned = 0;  // geplante Schlafdauer in s
RTC_DATA_ATTR bool     rtc_maint_request = false;  // Taster wurde im Wachzustand gedrückt

RTC_DATA_ATTR bool     rtc_btn_low_at_sleep = false;  // Kontakt war beim Einschlafen geschlossen

static volatile bool wakeBtnLatched = false;
static void IRAM_ATTR onWakeButton() { wakeBtnLatched = true; }
#endif

// Taster-Pin vom RTC- zurück in den Digitalbetrieb, Drücke ab jetzt merken
void wakeButtonInit() {
#ifdef WAKE_BTN_PIN
  rtc_gpio_deinit(WAKE_BTN_PIN);
  pinMode(WAKE_BTN_PIN, INPUT_PULLUP);
  delay(2);                                    // Pull-up einschwingen lassen
  // Ein schon beim Einschlafen geschlossener (hängender) Kontakt zählt nicht als neuer Druck
  wakeBtnLatched = (digitalRead(WAKE_BTN_PIN) == LOW) && !rtc_btn_low_at_sleep;
  attachInterrupt(WAKE_BTN_PIN, onWakeButton, FALLING);
#endif
}

// true, wenn seit dem letzten Aufruf gedrückt wurde
bool wakeButtonTaken() {
#ifdef WAKE_BTN_PIN
  if (wakeBtnLatched) { wakeBtnLatched = false; return true; }
#endif
  return false;
}

// true, wenn dieser Boot durch den Taster ausgelöst wurde (Wecken oder vorgemerkter Druck)
bool wokenByButton() {
#ifdef WAKE_BTN_PIN
  return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0 || rtc_maint_request;
#else
  return false;
#endif
}

void clearMaintRequest() {
#ifdef WAKE_BTN_PIN
  rtc_maint_request = false;
#endif
}

// Beim Einschlafen wurde die volle Schlafdauer verbucht. Hat der Taster früher geweckt,
// den nicht verschlafenen Rest wieder abziehen. Vor syncNTP() aufrufen!
void correctTimeAfterEarlyWake() {
#ifdef WAKE_BTN_PIN
  if (esp_sleep_get_wakeup_cause() != ESP_SLEEP_WAKEUP_EXT0) return;
  time_t slept = time(nullptr) - rtc_sleep_started;
  if (slept >= 0 && slept < (time_t)rtc_sleep_planned) {
    rtc_ntp_accum_s -= rtc_sleep_planned - (uint32_t)slept;
  }
#endif
}

// Hilfsfunktion: Vergleich für qsort (wird auch in battery.ino verwendet)
int cmpUint32(const void *a, const void *b) {
  uint32_t va = *(const uint32_t *)a;
  uint32_t vb = *(const uint32_t *)b;
  if (va < vb) return -1;
  if (va > vb) return 1;
  return 0;
}

// Hardware herunterfahren und Deep Sleep für sleep_s Sekunden einleiten.
// Aktualisiert rtc_ntp_accum_s (Sleep-Dauer + bisherige Wake-Zeit).
static void shutdownAndSleep(uint32_t sleep_s) {
  rgbBlinking = false;
  oledSleepNotice(sleep_s);   // Display (falls an) noch kurz lesbar halten
  oledOff();
  fadeLedOff();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  esp_camera_deinit();
  // XCLK stoppen, um HF-Störungen im Schlaf zu vermeiden
  ledcDetach(LEDC_CHANNEL_0);
  pinMode(CAM_PIN_XCLK, INPUT);
#ifdef BOARD_LILYGO_TCAM_S3
  // Kamera-Steuerpins hochohmig, dann Kamera-Rails und IR-Versorgung per AXP2101 aus
  pinMode(CAM_PIN_RESET, INPUT);
  pinMode(CAM_PIN_SIOD, INPUT);
  pinMode(CAM_PIN_SIOC, INPUT);
  pmuCameraPower(false);
  pmuIrSupply(false);
#endif
  // IR-LED LEDC freigeben, Pin definiert LOW setzen
#ifndef IR_LED_ONOFF
  ledcDetach(IR_LED_PIN);
  pinMode(IR_LED_PIN, OUTPUT);
  digitalWrite(IR_LED_PIN, LOW);
#endif

#ifdef WAKE_BTN_PIN
  // Taster während des Wachzustands gedrückt → nur kurz schlafen, dann Wartungsmodus
  if (wakeButtonTaken()) {
    rtc_maint_request = true;
    sleep_s = 1;
  }
#endif

  // NTP-Zeitakkumulator: Sleep-Dauer + aktuelle Wake-Laufzeit erfassen
  rtc_ntp_accum_s += sleep_s + (uint32_t)(millis() / 1000);

  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  esp_sleep_enable_timer_wakeup((uint64_t)sleep_s * 1000000ULL);
#ifdef WAKE_BTN_PIN
  rtc_sleep_started = time(nullptr);
  rtc_sleep_planned = sleep_s;
  // Nur scharf schalten, wenn der Kontakt offen ist: sonst sofortiges Wiederaufwachen
  // und bei hängendem Taster eine Endlosschleife, die den Akku leert.
  detachInterrupt(WAKE_BTN_PIN);
  rtc_btn_low_at_sleep = (digitalRead(WAKE_BTN_PIN) == LOW);
  if (!rtc_btn_low_at_sleep) {
    rtc_gpio_pullup_en(WAKE_BTN_PIN);      // 3V3 an der Leiste (DCDC3) ist im Sleep aus
    rtc_gpio_pulldown_dis(WAKE_BTN_PIN);
    esp_sleep_enable_ext0_wakeup(WAKE_BTN_PIN, 0);
  } else {
    logLine("[SLEEP] GPIO16 liegt auf GND – Taster-Wecken nicht aktiv\n");
  }
#endif
  Serial.flush();
  esp_deep_sleep_start();
}

// Normaler Schlaf (cfg.sleep_interval_s)
void enterDeepSleep() {
  logLine("[SLEEP] Deep Sleep für %us\n", cfg.sleep_interval_s);
  shutdownAndSleep(cfg.sleep_interval_s);
}

// Nachtschlaf bis cfg.sleep_start_h – Health-Flag zurücksetzen für nächste Morgen-Mail
void enterNightSleep() {
  uint32_t sleep_s = secondsUntilMorning();
  uint32_t h       = sleep_s / 3600;
  uint32_t m       = (sleep_s % 3600) / 60;
  logLine("[SLEEP] Nachtschlaf %uh%02um bis %02d:00 Uhr\n",
          h, m, cfg.sleep_start_h);
  prepareForNight();
  shutdownAndSleep(sleep_s);
}
