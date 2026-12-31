# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Sopobihocam (Solar Powered Bird House Camera) — ESP32-S3 CAM firmware (OV2640 NoIR camera) with two operating modes:

- **Mode 0 (daily)**: Wakes once per morning, sends a health-check email with snapshot and a mailto link to switch modes, checks IMAP inbox for a command email, then sleeps until the next morning. No web UI, no stream server. Designed for low-activity periods (no bird in nest yet).
- **Mode 1 (active)**: Wakes every `sleep_interval_s` seconds (default 60s), waits up to `wait_for_client_s` seconds (default 15s) for a browser to connect, streams MJPEG video on demand, provides a tab-based configuration web UI.

Both modes: monitor battery voltage, send warning emails via SMTP when battery is low, support configurable night sleep windows, and offer OTA firmware updates via browser.

**Mode switching**: daily→active via email (reply to the mailto link in the health mail, or send any email with `cfg.imap_cmd` as subject to `cfg.mail_user`). active→daily via button in the web UI (Zeitplan tab). Mode persisted in NVS.

## Hardware

- Freenove ESP32-S3-WROOM CAM board with OV2640 NoIR camera module
- Li-Ion 2500mAh battery, solar charging via "Raspberry Pi Solar Power Manager Module D" (6–24V input, 5V/3A output)
- ESP32 powered from the 5V output of the Solar Power Manager; BATT+ terminal connected directly to GPIO3 voltage divider for battery measurement
- Battery voltage measured via ADC (GPIO3) through a 100kΩ/100kΩ voltage divider → two-parameter calibration: BATT_ADC_OFFSET_MV=27, BATT_DIVIDER_RATIO=2.0143 (verified: (2000+27)/1000×2.0143 = 4.083V ✓)
- Uses `analogReadMilliVolts()` (ESP32 Arduino core 3.x) for factory eFuse ADC calibration
- RGB LED: WS2812 on GPIO48 — blue=booting, green=WiFi OK (briefly), red=streaming, bright red blink=AP mode
- Blue LED: GPIO2 (onboard, unused)
- Onboard green power LED (hardwired, cannot be disabled, ~3mA)
- IR LED: BC547 NPN transistor on GPIO14 (PWM via LEDC); lights up when camera is active; brightness adjustable via web UI
- **Note:** CAM_PIN_PWDN = -1 (not routed on this board) → camera module cannot be powered down in deep sleep → ~20mA quiescent current from camera module

## Build

Arduino IDE 2.3.5, ESP32 board package 3.3.7. Partition scheme: Default 8MB with spiffs (OTA-fähig).

**Achtung:** Die Pfade enthalten `<username>` — bitte durch den eigenen Windows-Benutzernamen ersetzen.

**Compile only** (für OTA-Upload – erzeugt nur die `.bin` im `build/`-Ordner):

```
"C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe" compile --fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashMode=qio,FlashSize=8M,PartitionScheme=default_8MB" --libraries "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\libraries" --output-dir "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam\build" "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam" && del /q "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam\build\*.bootloader.bin" "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam\build\*.partitions.bin" "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam\build\*.merged.bin" "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam\build\*.elf" "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam\build\*.map"
```

Binary liegt danach unter: `build\Sopobihocam.ino.bin`

**Compile + USB-Upload** (nur wenn Gerät nicht im Deep Sleep, Serial Monitor geschlossen, COM8):

```
"C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe" compile --fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashMode=qio,FlashSize=8M,PartitionScheme=default_8MB" --libraries "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\libraries" --upload --port COM8 "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam"
```

**Note:** COM8 is not available while the device is in deep sleep. To enter bootloader mode before upload:
Hold BOOT → press and release RESET → release BOOT → start upload.

## Architecture

The firmware follows a state machine:

```
BOOT → MeasureBatt
  ├─ batt low & !mail_sent → WiFi → NTP → SendMail → NightSleep (bis sleep_start_h)
  ├─ batt low &  mail_sent → NightSleep (bis sleep_start_h)
  └─ batt OK →
       ├─ cfg.mode == 0 (täglich):
       │    CameraInit → WiFi (STA) → NTP → HealthMail (mit mailto-Link) → IMAPCheck
       │      ├─ Befehl gefunden → cfg.mode=1, saveConfig() → DeepSleep (kurz)
       │      └─ kein Befehl → NightSleep (bis sleep_start_h)
       │    WiFi-Fehler → NightSleep; Camera-Fehler → HealthMail ohne Foto → IMAPCheck → Sleep
       │
       └─ cfg.mode == 1 (aktiv):
            CameraInit → TryWiFi (STA) → NTP → HealthMail (1×/Tag) → Ready
                                     └─ Timeout 60s → StartAP(192.168.4.1) → Ready
            Ready:
              ├─ Serve config web UI on port 80 (STA or AP mode, 4 tabs)
              ├─ MJPEG stream on port 81 /stream
              ├─ JPEG snapshot on port 81 /jpg (liveness check, web UI preview)
              ├─ No client within wait_for_client_s + isNightTime() → NightSleep
              ├─ No client within wait_for_client_s + !isNightTime() → DeepSleep
              └─ Stream client connects → awake indefinitely → client disconnects → DeepSleep

DeepSleep → wake after sleep_interval_s seconds (default 60s)
NightSleep → wake at sleep_start_h (default 08:00), resets health_mail_sent_today flag
```

### Key subsystems
- **NVS configuration**: wifi_ssid, wifi_pass, wait_for_client_s, sleep_interval_s, batt_min_v, mail_host, mail_port, mail_user, mail_pass, mail_to, mail_sent_flag, led_brightness, sleep_start_h, sleep_end_h, mail_snapshot, mail_log, **mode** (0=täglich/1=aktiv), **imap_host** (default: imap.strato.de), **imap_port** (default: 993), **imap_cmd** (default: sopobihocam:aktiv)
- **Web UI**: Tab-based configuration page on port 80 (AP 192.168.4.1 or STA) with 4 tabs (only in mode 1):
  - **Kamera**: live JPEG preview (polling /jpg), IR LED brightness slider, stream URL
  - **Zeitplan**: wait_for_client_s, sleep_interval_s, night sleep window (sleep_start_h / sleep_end_h), current NTP time display, battery voltage, batt_min_v, reset battery warning; **current mode display** + "Zurück auf täglich" button (only visible in mode 1, sets mode=0, saves NVS via GET /setmode?mode=0)
  - **Mail**: SMTP configuration, mail_snapshot/mail_log checkboxes, connection test; **IMAP fields**: imap_host, imap_port, imap_cmd
  - **System**: WiFi SSID/password, log diagnostics (download/clear/size), OTA firmware update with progress bar
  - Heartbeat ping every `wait_for_client_s/3` ms keeps camera awake while config page is open
- **Sleep logic**:
  - `streamClientConnected = true` while MJPEG client is connected → no sleep
  - `lastClientActivity` reset by web UI heartbeat (/ping) → no sleep while config page open
  - If `!streamClientConnected` and `millis() - lastClientActivity > wait_for_client_s`:
    - Night time (h >= sleep_end_h or h < sleep_start_h) → `enterNightSleep()` (long sleep until sleep_start_h)
    - Day time → `enterDeepSleep()` (short sleep for sleep_interval_s)
  - Low battery → always `enterNightSleep()` (prevents drain through 60s short cycles)
- **NTP time management** (`time_manager.ino`): NTP sync via `configTzTime()` with CET/CEST timezone. Time survives deep sleep via two RTC variables: `rtc_ntp_unix_ts` (boot-normalized UTC timestamp) + `rtc_ntp_accum_s` (accumulated seconds across sleep cycles). Formula: `getEstimatedTime() = rtc_ntp_unix_ts + rtc_ntp_accum_s + millis()/1000`. **Wichtig:** ESP32-S3 interner RC-Oszillator driftet ±5% → bei 14h Nachtschlaf bis zu 42 Minuten. `syncNTP()` setzt Systemuhr vor dem SNTP-Start auf Epoche zurück, damit `getLocalTime()` auf die echte NTP-Antwort wartet (nicht die gedriftete RTC-Zeit akzeptiert).
- **MJPEG streaming**: Port 81 `/stream` via `esp_http_server`, adaptive pacing (delay = 100ms − tTotal; if tSend > 60ms: delay += tSend; clamped 20–500ms). Sets `streamClientConnected=true` on connect, `false` on disconnect. Increments `rtc_conn_count`.
- **JPEG snapshot**: Port 81 `/jpg` on same httpd instance as /stream. Used for browser live preview (JS polling in web UI) and liveness check in SopobihocamApp.html.
- **Mail (SMTP)**: Warning when batt_v < batt_min_v; max 3 retries × 10s; mail_sent_flag in NVS prevents repeated sending; manual reset via web UI. SMTP connection test via web UI. Library: **ReadyMail 0.3.8** (Mobizt).
- **Health-check mail** (`health_check.ino`): Daily status mail sent on first morning wake after sleep_start_h. Contains battery voltage + connection count. **HTML body** with battery voltage, connection count, current mode, and (only in mode 0) a `mailto:` link pre-filled with `cfg.imap_cmd` as subject → one click switches to active mode. Plain-text fallback always included. Optional JPEG snapshot attachment (`cfg.mail_snapshot`) and log file attachment (`cfg.mail_log`). RTC-persistent variables: `rtc_conn_count` (reset after successful send), `rtc_health_mail_sent_today` (reset in `prepareForNight()`). On failure: retries on next 60s/morning wake cycle.
- **IMAP command receiver** (`imap_receiver.cpp`): In mode 0, after sending the health mail, connects to `cfg.imap_host:cfg.imap_port` (SSL, port 993, `ssl.setInsecure()`), authenticates with `cfg.mail_user`/`cfg.mail_pass`, selects INBOX, searches for UNSEEN messages with `cfg.imap_cmd` in subject, marks found UIDs as SEEN, returns true if found. No body fetch. On true: sets `cfg.mode=1`, calls `saveConfig()`, enters short deep sleep. IMAP credentials = same account as SMTP (Strato: imap.strato.de:993).
- **Logger** (`logger.ino`): LittleFS ring buffer (32 KB max). Each line timestamped `[T+Xs|HH:MM:SS]` (boot seconds + NTP wall clock). Rotation: discards older half when exceeding LOG_MAX_SIZE (checked every 25 writes). HTTP endpoints: GET `/log` (download), GET `/clearlog` (delete), GET `/logsize` (JSON size). `readLogBuffer()` for mail attachment.
- **OTA firmware update**: Browser-based upload via POST `/update` in web UI (System tab). Uses `Update.h`, progress bar in JS, auto-restart on success.
- **Camera**: OV2640 NoIR, XCLK 20 MHz, VGA JPEG q12, fb_count=2 (PSRAM), up to 3 init attempts; on failure: warning mail + sleep. AE warmup: 5 frames × 300ms discarded. Settings: vflip=1, hmirror=1, aec2=0 (no night mode), gainceiling=4X.
- **IR LED**: GPIO14, BC547 NPN, PWM via LEDC (1kHz, 8-bit). Brightness 0–100% via web UI, stored in NVS. Fade-in on boot, fade-out on sleep. LEDC setup after camera init to avoid timer conflict.
- **mDNS hostname**: `sopobihocam` → `sopobihocam.local` and `sopobihocam.fritz.box`
- **WiFi hostname**: `WiFi.setHostname(MDNS_HOSTNAME)` called before `WiFi.begin()` → appears in FritzBox DNS as `sopobihocam.fritz.box`

### URLs
- `http://sopobihocam.fritz.box/` — configuration web UI (port 80)
- `http://sopobihocam.fritz.box:81/stream` — MJPEG stream (browser direct)
- `http://sopobihocam.fritz.box:81/jpg` — JPEG snapshot (liveness check, web UI preview)
- `http://krisha.fritz.box:8123/local/SopobihocamApp.html` — viewer app (hosted on HA)

Note: /stream and /jpg share one httpd instance on port 81. During streaming the httpd task is blocked by the MJPEG while-loop; /jpg is only used before streaming starts (liveness check) and for the web UI preview.

### SopobihocamApp.html (viewer app)
Single-page app, abgelegt auf Home Assistant unter `/config/www/`, Aufruf `http://krisha.fritz.box:8123/local/SopobihocamApp.html` (mit `http`; `https` und `file://` zeigen kein Kamerabild).
- Kamera-Adresse im Einstellungsbildschirm (localStorage, aktuell `vogelhaus.fritz.box`)
- Fragt `/jpg` ab, bis die Kamera antwortet, zeigt dann `/stream`; liest alle 30 s `/battery` (Akku, Modus, Intervall, Nachtruhe, IR, Nachtsicht)
- Schalter IR-Licht (`/led`) und Nachtsicht (`/night`), Link zur Konfiguration

### Libraries
- `esp_camera.h`, `WiFi.h`, `WebServer.h`, `Preferences.h` (NVS), `ESPmDNS.h`, `LittleFS.h`, `Update.h` — ESP32 Arduino core 3.3.7
- **ReadyMail 0.3.8** (Mobizt) — installed in `C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\libraries`

### Why .cpp instead of .ino for some files
`stream_server.cpp`, `mail_sender.cpp`, and `imap_receiver.cpp` are deliberately `.cpp` rather than `.ino`: the Arduino preprocessor generates automatic forward declarations for `.ino` files **before** the `#include` directives, which causes types like `SMTPStatus` or `IMAPStatus` to be unknown. `.cpp` files are compiled without this mechanism.

**Important**: `imap_receiver.cpp` defines both `#define ENABLE_SMTP` and `#define ENABLE_IMAP` because ReadyMail's IMAP internals include SMTP headers. Both `.cpp` files include `ReadyMail.h`, which defines `ReadyMailClass ReadyMail;` at line 175 as a non-inline global. This caused a linker error ("multiple definition of `ReadyMail`"). **Fix applied**: in `imap_receiver.cpp`, `#define ReadyMail _ReadyMail_imap_suppress_` is placed before the include (renames the definition to a throw-away symbol), then `#undef ReadyMail` after the include. Since `imap_receiver.cpp` never calls `ReadyMail` directly (only uses `IMAPClient`), no `extern` reference is needed. The authoritative `ReadyMail` instance lives in `mail_sender.cpp`.

## Current State (as of 2026-05-20)

### Working features
- **Two operating modes** (NVS-persistent, default: mode 0):
  - **Mode 0 (täglich)**: one wake per morning, health mail with HTML mailto-link, IMAP check, night sleep
  - **Mode 1 (aktiv)**: wakes every `sleep_interval_s` (default 60s), waits `wait_for_client_s` (default 15s) for browser
- MJPEG stream on port 81 (`/stream`) + JPEG snapshot (`/jpg`) on same httpd instance (mode 1 only)
- Tab-based web UI on port 80: Kamera (preview, IR LED), Zeitplan (timing, night sleep, battery, **mode display + switch**), Mail (SMTP config, snapshot/log options, **IMAP config**), System (WiFi, log diagnostics, OTA) — mode 1 only
- IR LED (GPIO14, BC547): PWM brightness 0–100%, fade-in/out, stored in NVS (mode 1 only, stays off in mode 0)
- RGB LED (WS2812, GPIO48): blue=boot, green=ready (1s), red=active, bright red blink=AP mode
- Battery measurement: GPIO3 (ADC1_CH2), `analogReadMilliVolts()` + offset 27mV + ratio 2.0143, median of 16 samples; verified 4.083V
- NTP time sync with CET/CEST timezone, time survives deep sleep via RTC accumulator
- Configurable night sleep window (default 22:00–08:00): long sleep until morning instead of 60s cycles
- Daily health-check mail (first morning wake): battery voltage, connection count, **HTML body with mailto link** (mode 0) or plain info (mode 1), optional JPEG snapshot + log attachment
- **IMAP command receiver**: checks inbox for mode-switch email (mode 0 only, once per morning)
- LittleFS logger: 32 KB ring buffer with timestamps, download/clear via web UI, attachable to health mail
- OTA firmware update via browser upload (System tab, mode 1 only)
- Timer-based deep sleep (short: `sleep_interval_s`, long: until `sleep_start_h`)
- Low battery always triggers long night sleep (prevents drain through short cycles)
- PSRAM active (fqbn option: `PSRAM=opi`)
- ReadyMail 0.3.8: battery warning mail, health mail (HTML+text), SMTP connection test, **IMAP inbox check**
- Viewer app (`SopobihocamApp.html`) on HA with auto-reconnect, battery display, config link

### Not yet tested after last change (as of 2026-05-20)
- IMAP connection to imap.strato.de (ReadyMail 0.3.8 IMAPClient API — verify against library headers before changing)

### Fixed since initial implementation
- **Linker error "multiple definition of `ReadyMail`"** — fixed 2026-05-20: `imap_receiver.cpp` now uses `#define ReadyMail _ReadyMail_imap_suppress_` before the include to prevent a second definition. See note in "Why .cpp" section.

### Deep sleep sequence (`shutdownAndSleep()` in sleep_manager.ino)
1. `rgbBlinking = false` + `fadeLedOff()` — fades out IR LED and RGB indicator
2. `WiFi.disconnect(true)` + `WiFi.mode(WIFI_OFF)` + `esp_camera_deinit()`
3. Stop XCLK: `ledcDetach(LEDC_CHANNEL_0)` + `pinMode(CAM_PIN_XCLK, INPUT)`
4. IR LED GPIO cleanup: `ledcDetach(IR_LED_PIN)` + `pinMode(IR_LED_PIN, OUTPUT)` + `digitalWrite(IR_LED_PIN, LOW)`
5. Update `rtc_ntp_accum_s += sleep_s + millis()/1000` (NTP time accumulator)
6. `esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL)`
7. `esp_sleep_enable_timer_wakeup(sleep_s × 1_000_000)`
8. `Serial.flush()` + `esp_deep_sleep_start()`

Two entry points: `enterDeepSleep()` (short, `cfg.sleep_interval_s`) and `enterNightSleep()` (long, until `sleep_start_h`, calls `prepareForNight()` to reset health mail flag).

### Sleep behavior (important for debugging)
- **Stream connected** (`streamClientConnected=true`): camera stays awake indefinitely
- **Web UI open**: heartbeat /ping every `wait_for_client_s/3` resets `lastClientActivity` → no sleep
- **No stream, no web UI, daytime**: after `wait_for_client_s` seconds → `enterDeepSleep()`
- **No stream, no web UI, night time**: after `wait_for_client_s` seconds → `enterNightSleep()`
- **Stream disconnects**: `streamClientConnected=false`, `lastClientActivity=millis()` → sleep after `wait_for_client_s`
- **Low battery**: always `enterNightSleep()` regardless of time of day

### Pin assignment
- Battery ADC: GPIO3 (ADC1_CH2), 100kΩ/100kΩ voltage divider
- RGB LED: GPIO48 (WS2812)
- Blue LED: GPIO2 (unused)
- IR LED: GPIO14 (BC547 NPN, LEDC PWM)
- Camera XCLK: GPIO15 (LEDC_CHANNEL_0)
- Camera I2C: SIOD=GPIO4, SIOC=GPIO5

### File structure
- `Sopobihocam.ino` — main sketch: setup() state machine (mode 0 + mode 1 branches), loop() with sleep logic
- `config.h` — pin definitions, constants, Config struct (incl. mode/imap_* fields), extern declarations
- `battery.ino` — ADC voltage measurement (median of 16 calibrated samples)
- `camera_manager.ino` — OV2640 init with retries, sensor settings, AE warmup
- `wifi_manager.ino` — STA connection, AP fallback, mDNS
- `stream_server.cpp` — esp_http_server on port 81: /stream (MJPEG) + /jpg (snapshot)
- `mail_sender.cpp` — ReadyMail SMTP: warning mail, health mail (HTML+text, mailto link), connection test; `urlEncode()` helper
- `imap_receiver.cpp` — ReadyMail IMAP: `checkImapForCommand()` — SEARCH UNSEEN + STORE \Seen; ENABLE_SMTP + ENABLE_IMAP both defined
- `sleep_manager.ino` — shutdownAndSleep(), enterDeepSleep(), enterNightSleep()
- `nvs_manager.ino` — Preferences load/save for all config fields (incl. mode, imap_host, imap_port, imap_cmd)
- `web_ui.ino` — WebServer on port 80: config page (HTML/JS), all AJAX endpoints, LED control, OTA; /setmode handler
- `ir_led.ino` — LEDC PWM setup and duty control for IR LED
- `time_manager.ino` — NTP sync, RTC time accumulator, isNightTime(), secondsUntilMorning()
- `health_check.ino` — daily morning health mail with optional snapshot/log
- `logger.ino` — LittleFS ring buffer logger with HTTP endpoints
- `SopobihocamApp.html` — viewer app (hosted on Home Assistant)

### Power consumption (measured)
- Deep sleep: **~23mA** (camera module ~20mA not power-gatable + hardwired power LED ~3mA)
- Active (WiFi + camera + streaming): **~180mA**
- Battery 2500mAh → runtime on sleep alone: ~4.5 days (without solar)
- Solar panel: 330×200mm, Vmpp=18V, Impp=0.6A → ~10.8W rated power (sufficient for breeding season April–July)

## Important Rules

- Energy efficiency is critical — the device is solar/battery powered. Minimize wake time.
- HTTP without TLS is acceptable (local network), but structure code so TLS can be added later.
- On unclear requirements, ask before generating code.
- Always check installed library versions before making changes.
- Ensure Arduino IDE compatibility.
- Generate structured, commented code (German comments are acceptable).
- Before uploading: always ask user to close Serial Monitor and confirm board is connected on COM8.

## Board-Migration: LILYGO T-Camera S3 V1.6 (Branch `lilygo-t-camera-s3`, Stand 2026-12-25)

Board-Auswahl per `#define BOARD_LILYGO_TCAM_S3` / `BOARD_FREENOVE_S3_CAM` in `config.h`. **Nur kompiliert, noch nicht geflasht/getestet.**

- Pins: siehe `config.h` (Kamera aus LILYGO `utilities.h`; SIOD=5/SIOC=4, XCLK=38, RESET=39). PMU/OLED-I2C: SDA=7, SCL=6.
- `pmu_manager.cpp` (einzige Datei mit XPowersLib 0.3.3): `pmuInit()` (TS-Messung aus, Laden 4.2V/500mA, PIR/Mikro aus, OLED per 0xAE aus), `pmuCameraPower()` (ALDO1 1.8V / ALDO2 2.8V / ALDO4 3.0V), `pmuIrSupply()` (DCDC3 3.3V), `pmuBatteryVoltage()`. **DCDC1 nie abschalten** (ESP32).
- Akkuspannung kommt vom AXP2101 (0 V = kein Akku → USB-Betrieb), Spannungsteiler/ADC-Code nur noch für Freenove.
- IR-LED (Stand 2026-12-28): **nur An/Aus, ohne Transistor/PWM**, `IR_LED_ONOFF` in `config.h`. LED + Vorwiderstand direkt zwischen 3V3 (DCDC3, per `pmuIrSupply()` geschaltet) und GND am 5-Pin-Stecker; GPIO16 frei. Web-UI-Slider >0 = an. (alt: GPIO14 = jetzt Kamera D0.) Keine RGB-/Status-LED mehr (GPIO48 = Kamera D2) → `statusLedWrite()` ist No-Op.
- Leere WiFi-SSID in Modus 0 → AP/Web-UI-Pfad (sonst nie konfigurierbar).
- Kamera-Rails werden in `initCamera()` ein- und in `shutdownAndSleep()` ausgeschaltet.
- FQBN (compile): `esp32:esp32:esp32s3:PSRAM=opi,FlashMode=qio,FlashSize=16M,PartitionScheme=default_8MB,CDCOnBoot=cdc`. Download-Modus: BOOT halten, RST drücken, RST loslassen.
- Installiert: ESP32-Core 3.3.12, ReadyMail 0.4.2 (nicht mehr 0.3.8 – IMAP/SMTP-API prüfen), XPowersLib 0.3.3.
- Ungetestet: Sleep-Strom (Ziel <1 mA), Laden, Bildausrichtung (vflip/hmirror), XCLK 20 MHz, IR-LED-Schaltung (3.3V/DCDC3).
- **OLED + BOOT-Taste** (`oled_status.cpp`, U8g2 2.36.19, SSD1306 128x64 @0x3C, teilt Wire mit PMU): zeigt Modus, IP/AP, Uhrzeit, Akku (V, %, Laden) und letzte Statusmeldung (`oledMessage()`). Nach Kaltstart 60 s an, nach Timer-Wake aus (Energie). Kurzer BOOT-Druck (nur in `loop()`, also Modus 1): Display 60 s an + Wach-Timer zurück. Langer Druck (≥3 s): Modus 1 → 0 (NVS) + Deep Sleep. BOOT nie beim Reset halten (Download-Modus). Kein Tasten-Wake aus dem Deep Sleep. Ungetestet: U8g2 ruft intern `Wire.begin()` erneut auf (Pins 7/6 prüfen).
- **PIR** (GPIO17, Versorgung ALDO3) bewusst deaktiviert: nicht so verbaubar, dass er etwas sieht.
- **Stromversorgung (entschieden 2026-12-28):** Panel → Mini560 (5 V, vorher Eingangsspannung prüfen: Mini560 max. ca. 20 V, Panel-Leerlaufspannung messen) → USB-C (VBUS, z. B. aufgeschnittenes USB-A-auf-C-Kabel); LiPo am JST-Akkuanschluss, Laden durch AXP2101 (4.2 V/500 mA). Solar Power Manager und SD05CRMA entfallen. Akku nie gleichzeitig an anderem Lader, JST-Polarität vorher messen.
- **Web-UI neu (2026-12-28)**: Tabs Live / Zeitplan / Mail / System, mobil zuerst, Hell/Dunkel per `prefers-color-scheme`, feste Speichern-Leiste (nicht auf „Live“). IR-Licht ist ein An/Aus-Schalter (`/led?brightness=0|100`). Live-Bildabfrage (`/jpg`) läuft nur, solange der Live-Tab sichtbar ist. Konfigurationswerte werden per `hesc()` maskiert. `/battery` liefert zusätzlich `percent`, `charging`, `usb`. `/save` lehnt „Aktiv ab ≥ Aktiv bis“ mit Fehlermeldung ab. AP-Modus bleibt 10 min wach (`AP_WAKE_MS`). Noch nicht im Browser getestet.
- **Modus-Umschalter (2026-12-28)**: In der Web-UI (Zeitplan) ein Toggle „Täglich ↔ Intervall“ (`/setmode?mode=0|1`; „Intervall“ = bisher „aktiv“, NVS-Wert mode=1). BOOT-Taste lang (≥3 s) schaltet in beide Richtungen, wirkt nur bei laufender `loop()` (Intervall-Modus oder Wartungsfenster nach manuellem Reset/Einschalten, `serviceSession`). Mail-Texte (Health-Mail, mailto-Link) sagen ebenfalls „Intervall“; nur der Standard-Befehlsbetreff `sopobihocam:aktiv` (`DEFAULT_IMAP_CMD`) blieb unverändert, damit bereits gespeicherte Befehle gültig bleiben.
- **Wartungsmodus (2026-12-30, ersetzt ältere Angaben zu Wartungsfenster/OLED-60-s oben)**: Start durch Taster GPIO16→GND (`WAKE_BTN_PIN`, ext0-Wake mit internem RTC-Pull-up; 3V3 an der Leiste ist im Sleep aus) oder Einschalten/Reset. Web-UI in beiden Modi, OLED nur hier (ganze Dauer). Ende frühestens nach 2 min (`MAINT_MIN_MS`) und erst ohne Web-Verbindung; dann Modus 0 → Nachtschlaf, Modus 1 → Deep Sleep bzw. Nachtschlaf. Nach Taster-Wecken keine Health-Mail. Druck im Wachzustand wird gemerkt. Bei niedrigem Akku kein Wartungsmodus. Am 2026-12-30 per USB (COM12) geflasht, Verhalten noch nicht getestet.
- **Viewer (2026-12-30)**: `SopobihocamApp.html` ist die gepflegte Viewer-App (Kamera-Adresse einstellbar, aktuell `vogelhaus.fritz.box`). `/battery` liefert zusätzlich `mode`, `sleep_interval`, `sleep_start`, `sleep_end`; die App speichert sie und zeigt damit Countdown, Nachtruhe oder täglichen Modus. Die alte `sopobihocam.html` wurde am 2026-12-31 entfernt.
- `/led` und `/night` senden CORS-Header; `/battery` liefert auch `ir` und `night`.
- **Nachtsicht (2026-12-31)**: Schalter in Web-UI (Live) und App, `GET /night?on=0|1`, NVS `night_mode`. `applyNightMode()` setzt aec2 und 672 Leerzeilen (FLL/FLH) → etwa halbe Bildrate. Streifen im Dunkeln sind Verstärkerrauschen; DVDD (ALDO1) am 2026-12-31 von 1,8 auf 1,2 V gesenkt (Datenblattwert, weicht von LILYGO ab): Kamera läuft, Streifen nicht messbar besser. Nachtsicht hebt die Helligkeit um ca. 20 %, verringert die Streifen nicht.  Kameratakt XCLK 10 MHz (statt 20): Zeilenrauschen von ca. 3,0 auf 1,1 gesunken, beibehalten.
