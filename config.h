#ifndef CONFIG_H
#define CONFIG_H

// ============================================================
// Sopobihocam – Konfiguration und Pin-Definitionen
// Board: Freenove ESP32-S3-WROOM CAM mit OV2640 NoIR
// ============================================================

#include <Arduino.h>
#include <WebServer.h>
#include <esp_camera.h>

// --- Board-Auswahl: genau eins aktiv ---
#define BOARD_LILYGO_TCAM_S3      // LILYGO T-Camera S3 V1.6 (AXP2101-PMU)
// #define BOARD_FREENOVE_S3_CAM  // Freenove ESP32-S3-WROOM CAM (alt)

#ifdef BOARD_LILYGO_TCAM_S3
// --- Kamera-Pins (LILYGO T-Camera S3, utilities.h) ---
#define CAM_PIN_PWDN    -1
#define CAM_PIN_RESET   39
#define CAM_PIN_XCLK    38
#define CAM_PIN_SIOD     5
#define CAM_PIN_SIOC     4

#define CAM_PIN_D0      14   // Y2
#define CAM_PIN_D1      47   // Y3
#define CAM_PIN_D2      48   // Y4
#define CAM_PIN_D3      21   // Y5
#define CAM_PIN_D4      13   // Y6
#define CAM_PIN_D5      11   // Y7
#define CAM_PIN_D6      10   // Y8
#define CAM_PIN_D7       9   // Y9

#define CAM_PIN_VSYNC    8
#define CAM_PIN_HREF    18
#define CAM_PIN_PCLK    12

// --- PMU (AXP2101) / OLED teilen sich diesen I2C-Bus ---
#define PMU_I2C_SDA      7
#define PMU_I2C_SCL      6
#define PMU_IRQ_PIN      2

// --- Akku wird vom AXP2101 gemessen (kein ADC-Spannungsteiler) ---
#define BATT_NO_BATTERY_V  1.0f     // Unter diesem Wert: kein Akku → USB-Betrieb

// --- Keine RGB-/Status-LED am Board (GPIO48 = Kamera D2) ---
// --- IR-LED: nur AN/AUS, ohne Transistor, direkt an 3,3 V (DCDC3) + Vorwiderstand ---
//     Schalten über pmuIrSupply(); kein GPIO, kein PWM.
#define IR_LED_ONOFF

// --- Wartungstaster: GPIO16 (5-Pin-Leiste) gegen GND, interner Pull-up ---
//     Weckt aus dem Deep Sleep (ext0) bzw. startet im Wachzustand den Wartungsmodus.
#define WAKE_BTN_PIN    GPIO_NUM_16

#else  // BOARD_FREENOVE_S3_CAM
// --- Kamera-Pins (Freenove ESP32-S3-WROOM) ---
#define CAM_PIN_PWDN    -1
#define CAM_PIN_RESET   -1
#define CAM_PIN_XCLK    15
#define CAM_PIN_SIOD     4
#define CAM_PIN_SIOC     5

#define CAM_PIN_D0      11
#define CAM_PIN_D1       9
#define CAM_PIN_D2       8
#define CAM_PIN_D3      10
#define CAM_PIN_D4      12
#define CAM_PIN_D5      18
#define CAM_PIN_D6      17
#define CAM_PIN_D7      16

#define CAM_PIN_VSYNC    6
#define CAM_PIN_HREF     7
#define CAM_PIN_PCLK    13

// --- Batterie-ADC ---
#define BATT_ADC_PIN        3       // GPIO3, ADC1_CH2 (funktioniert bei WiFi)
#define BATT_DIVIDER_RATIO  2.0143f // gemessenes Teilerverhältnis
#define BATT_ADC_OFFSET_MV  27      // fester ADC-Offset nach Kalibrierung
#define BATT_ADC_SAMPLES   16
#define BATT_NO_BATTERY_V  1.0f     // Unter diesem Wert: kein Akku → USB-Betrieb

// --- Onboard-LEDs ---
#define LED_BLUE_PIN      2
#define LED_RGB_PIN      48   // WS2812 RGB-LED
#define HAS_RGB_LED

// --- IR-LED (BC547 NPN-Transistor) ---
#define IR_LED_PIN            14
#endif

#define IR_LED_PWM_FREQ     1000
#define IR_LED_PWM_BITS        8

// --- Status-LED: auf dem LILYGO nicht vorhanden → No-Op ---
#ifdef HAS_RGB_LED
  #define statusLedWrite(r, g, b)  rgbLedWrite(LED_RGB_PIN, (r), (g), (b))
#else
  #define statusLedWrite(r, g, b)  ((void)0)
#endif

// --- PMU-Funktionen (pmu_manager.cpp, nur LILYGO; sonst No-Op-Stubs) ---
#ifdef BOARD_LILYGO_TCAM_S3
bool  pmuInit();
void  pmuCameraPower(bool on);
void  pmuIrSupply(bool on);
float pmuBatteryVoltage();
int   pmuBatteryPercent();
bool  pmuIsCharging();
bool  pmuVbusPresent();
// --- OLED + BOOT-Taste (oled_status.cpp) ---
void  oledInit();
void  oledMessage(const char *msg);
void  oledService();
void  oledStart();
void  oledOff();
void  oledSleepNotice(uint32_t sleep_s);
#else
inline void oledInit() {}
inline void oledMessage(const char*) {}
inline void oledService() {}
inline void oledStart() {}
inline void oledOff() {}
inline void oledSleepNotice(uint32_t) {}
inline bool  pmuInit()              { return true; }
inline void  pmuCameraPower(bool)   {}
inline void  pmuIrSupply(bool)      {}
inline float pmuBatteryVoltage()    { return 0.0f; }
inline int   pmuBatteryPercent()    { return -1; }
inline bool  pmuIsCharging()        { return false; }
inline bool  pmuVbusPresent()       { return false; }
#endif

// --- Timing-Konstanten ---
#define WIFI_STA_TIMEOUT_MS   60000
#define MAIL_RETRY_DELAY_MS   10000
#define MAIL_MAX_RETRIES          3
#define CAMERA_MAX_RETRIES        3

// --- NVS-Namespace ---
#define NVS_NAMESPACE  "sopobihocam"

// --- Firmware-Version (Kompilierzeit) ---
#define FIRMWARE_VERSION  (__DATE__ " " __TIME__)

// --- Logger ---
#define LOG_MAX_SIZE  (200 * 1024)  // 200 KB Ringspeicher
void logLine(const char* format, ...);

// --- Default-Werte ---
#define DEFAULT_WAIT_FOR_CLIENT_S   15    // Sekunden warten auf ersten Client
#define DEFAULT_SLEEP_INTERVAL_S    60    // Sekunden schlafen zwischen Checks
#define DEFAULT_BATT_MIN_V      3.3f
#define DEFAULT_MAIL_PORT       465
#define DEFAULT_SLEEP_START_H    8        // Erste aktive Stunde (Uhr)
#define DEFAULT_SLEEP_END_H     22        // Letzte aktive Stunde (Uhr)
#define DEFAULT_MAIL_SNAPSHOT  true       // Schnappschuss standardmäßig mitsenden
#define DEFAULT_MAIL_LOG       false      // Protokoll standardmäßig nicht mitsenden
#define DEFAULT_MODE            0         // 0 = täglich, 1 = Intervall
#define DEFAULT_IMAP_HOST       "imap.strato.de"
#define DEFAULT_IMAP_PORT       993
#define DEFAULT_IMAP_CMD        "sopobihocam:aktiv"

// --- Wartungsmodus ---
#define MAINT_MIN_MS     (2UL * 60UL * 1000UL)  // Mindestdauer: 2 min auf eine Web-Verbindung warten
#define MAINT_IDLE_MIN_MS 30000UL               // so lange ohne Anfrage = Verbindung beendet

// --- AP-Konfiguration ---
#define AP_SSID          "sopobihocam"
#define AP_IP            IPAddress(192, 168, 4, 1)
#define AP_GATEWAY       IPAddress(192, 168, 4, 1)
#define AP_WAKE_MS       (10UL * 60UL * 1000UL)  // AP außerhalb der Wartung: 10 min wach
#define AP_SUBNET        IPAddress(255, 255, 255, 0)
#define MDNS_HOSTNAME    "sopobihocam"

// --- MJPEG-Stream ---
#define STREAM_BOUNDARY  "frame"

// --- Konfigurationsstruktur ---
struct Config {
  String   wifi_ssid;
  String   wifi_pass;
  uint16_t wait_for_client_s;   // Sekunden warten auf ersten Client (5–120)
  uint16_t sleep_interval_s;    // Sekunden schlafen zwischen Checks (10–3600)
  float    batt_min_v;
  String   mail_host;
  uint16_t mail_port;
  String   mail_user;
  String   mail_pass;
  String   mail_to;
  bool     mail_sent_flag;
  uint8_t  led_brightness;      // 0–100 %
  uint8_t  sleep_start_h;       // Erste aktive Stunde (0–23), z.B. 8
  uint8_t  sleep_end_h;         // Letzte aktive Stunde (0–23), z.B. 22
  bool     mail_snapshot;       // JPEG-Schnappschuss an Health-Mail anhängen
  bool     mail_log;            // Protokoll (log.txt) an Health-Mail anhängen
  uint8_t  mode;                // 0 = täglich (1× pro Tag), 1 = Intervall (normales Polling)
  String   imap_host;           // IMAP-Server für Befehlsempfang
  uint16_t imap_port;           // IMAP-Port (993 = SSL)
  String   imap_cmd;            // Betreff-String zum Umschalten auf Modus 1
  bool     night_mode;          // Nachtsicht: längere Belichtung, halbe Bildrate
};

// --- Globale Variablen (extern) ---
extern Config cfg;
extern bool rgbBlinking;
extern volatile bool streamClientConnected;

void applyNightMode();      // camera_manager.ino: cfg.night_mode auf den Sensor anwenden

// --- Mail-Funktionen (mail_sender.cpp) ---
bool sendWarningMail(float batt_v);
bool sendHealthMail(float batt_v, uint32_t conn_count,
                    const uint8_t *jpg_buf, size_t jpg_len,
                    const uint8_t *log_buf, size_t log_len);
bool testMailConnection(const String &host, int port,
                        const String &user, const String &pass,
                        String &errorMsg);

// --- IMAP-Funktionen (imap_receiver.cpp) ---
bool checkImapForCommand();

// --- RTC-Variablen ---
extern uint32_t rtc_conn_count;      // health_check.ino, auch in stream_server.cpp
extern uint32_t rtc_ntp_accum_s;     // time_manager.ino, auch in sleep_manager.ino
extern WebServer server;
extern unsigned long lastClientActivity;
extern bool apMode;
extern bool serviceSession;       // true = Wartungsmodus
int wifiSignalPercent();   // wifi_manager.ino: 1–100 %, -1 = kein Heimnetz
extern uint8_t ledCurrentPct;

#endif // CONFIG_H
