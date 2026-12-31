# Sopobihocam

**So**lar **Po**wered **Bi**rd **Ho**use **Cam** — Eine solar- und akkubetriebene Nistkastenkamera auf Basis des LILYGO T-Camera S3 (ESP32-S3). Die Kamera schläft die meiste Zeit, wacht zeitgesteuert oder per Taster auf, überträgt Live-Video per MJPEG-Stream und schickt morgens eine Status-E-Mail. Konfiguration über eine Weboberfläche, Firmware-Updates per OTA.

Bedienung und Einrichtung: siehe [ANLEITUNG.md](ANLEITUNG.md).

---

## Funktionsübersicht

- **Zwei Betriebsmodi**
  - **Täglich** (Werkszustand): einmal pro Morgen aufwachen, Status-Mail senden, Postfach prüfen, weiterschlafen
  - **Intervall**: alle 60 s (einstellbar) aufwachen und 15 s (einstellbar) auf Besucher warten
- **Umschalten** per Weboberfläche, BOOT-Taste oder (Richtung Intervall) per E-Mail
- **Wartungsmodus** per Taster an GPIO16 oder durch Einschalten/Reset: Weboberfläche und OLED-Anzeige, in beiden Betriebsmodi
- **MJPEG-Live-Stream** im Browser, ohne Zusatzsoftware
- **Nachtruhe**: außerhalb der aktiven Stunden (Standard 8–22 Uhr) Langschlaf; Zeit per NTP mit Sommerzeit (CET/CEST)
- **IR-Licht** zum Ein- und Ausschalten
- **Nachtsicht**: längere Belichtung bei geringerer Bildrate
- **Weboberfläche** (Port 80) mit den Reitern **Live**, **Zeitplan**, **Mail** und **System**, hell oder dunkel je nach Geräteeinstellung
- **Status-E-Mail** morgens mit Akkuspannung, Verbindungsanzahl, optional Schnappschuss und Protokoll
- **Akkuwarnung** per E-Mail; bei Unterspannung nur noch Langschlaf
- **Diagnoseprotokoll** im Flash (max. 200 KB)
- **OTA-Firmware-Update** über den Browser
- **AP-Fallback**: ohne WLAN eigener Hotspot `sopobihocam` (192.168.4.1)
- **Viewer-App** für Home Assistant (`SopobihocamApp.html`)

---

## Hardware

| Komponente | Details |
|---|---|
| Board | LILYGO T-Camera S3 V1.6 (ESP32-S3-WROOM-1 N16R8: 16 MB Flash, 8 MB PSRAM) |
| Kamera | OV2640 NoIR (ohne IR-Sperrfilter) |
| Stromverwaltung | AXP2101 auf dem Board (Laden, Spannungsschienen, Akkumessung) |
| Anzeige | OLED SSD1306, 0,96", 128×64 |
| Akku | LiPo 2500 mAh am JST-Akkuanschluss |
| Solarmodul | 330×200 mm, Vmpp = 18 V, ca. 10,8 W |
| Spannungswandler | LM2596-Modul, auf 5,1 V eingestellt (Solarmodul → USB-C) |
| IR-LED | eine LED mit Vorwiderstand an der 5-poligen Leiste (3V3 und GND) |
| Taster | zwischen GPIO16 und GND (Wecken und Wartungsmodus) |

Die Firmware lässt sich in `config.h` weiterhin auf das frühere Freenove-Board umstellen (`BOARD_FREENOVE_S3_CAM`). Diese Dokumentation beschreibt nur das LILYGO-Board.

### Stromversorgung

```
Solarmodul → LM2596 (5,1 V) → USB-C ──► AXP2101 ──► ESP32, Kamera, OLED
                                          │ ▲
                            LiPo (JST) ◄──┘ └── lädt mit 4,2 V / 500 mA
```

> **Vor dem Anschließen prüfen**
> - **Ausgangsspannung des LM2596 messen** (5,1 V), bevor das Board angeschlossen wird. Ein verstelltes Potentiometer kann das Board beschädigen.
> - **Polarität des JST-Steckers messen**, bevor der Akku angeschlossen wird.
> - **Keine Temperaturüberwachung:** Die Messung ist abgeschaltet. LiPo-Akkus nicht unter 0 °C laden.
> - Den Akku nie gleichzeitig an einem zweiten Ladegerät betreiben.

### Pin-Belegung

| Funktion | GPIO |
|---|---|
| Kamera XCLK / RESET | 38 / 39 |
| Kamera I2C SDA / SCL | 5 / 4 |
| Kamera D0–D7 | 14, 47, 48, 21, 13, 11, 10, 9 |
| Kamera VSYNC / HREF / PCLK | 8 / 18 / 12 |
| I2C für AXP2101 und OLED (SDA / SCL) | 7 / 6 |
| AXP2101 IRQ | 2 |
| Weck-Taster (gegen GND) | 16 |
| BOOT-Taste | 0 |

5-polige Leiste: GPIO15, GPIO16, 3V3 (im Schlaf aus), GND, 5V/VSYS.

### Spannungsschienen (AXP2101)

| Schiene | Spannung | Verbraucher |
|---|---|---|
| ALDO1 | 1,2 V | Kamera DVDD (laut Datenblatt; LILYGO-Beispiel nutzt 1,8 V) |
| ALDO2 | 2,8 V | Kamera DOVDD |
| ALDO4 | 3,0 V | Kamera AVDD |
| DCDC3 | 3,3 V | 5-polige Leiste (IR-LED) |
| DCDC1 | 3,3 V | ESP32 — **nie abschalten** |

Der PIR-Sensor des Boards ist abgeschaltet, das Mikrofon wird nicht genutzt. Eine Status-LED gibt es nicht; die gelbe Lade-LED zeigt den Ladevorgang an.

### Stromverbrauch

Auf diesem Board **noch nicht gemessen**. Ziel im Deep Sleep ist unter 1 mA, weil die Kamera per AXP2101 abgeschaltet wird. Der AXP2101 kann selbst keinen Strom messen.

---

## Ablauf

```
BOOT → Akkumessung
  ├─ Akku niedrig → (einmalig Warnmail) → Nachtschlaf
  └─ Akku OK
       ├─ Start durch Taster oder Einschalten/Reset → Wartungsmodus
       │     Web-UI + OLED, mindestens 2 min, Ende ohne Web-Verbindung
       │       ├─ Täglich   → Nachtschlaf
       │       └─ Intervall → Deep Sleep (nachts: Nachtschlaf)
       ├─ Modus Täglich (WLAN-Name eingetragen)
       │     Kamera → WLAN → NTP → Status-Mail → Postfach prüfen
       │       ├─ Befehlsmail → Modus Intervall → Deep Sleep
       │       └─ sonst → Nachtschlaf
       └─ Modus Intervall (auch: Täglich ohne WLAN-Name)
             Kamera → WLAN (sonst Hotspot) → NTP → Status-Mail (1×/Tag) → bereit
               ├─ Stream läuft oder Web-UI offen → wach bleiben
               ├─ kein Besucher, tags   → Deep Sleep
               └─ kein Besucher, nachts → Nachtschlaf

Deep Sleep  → Aufwachen nach dem Schlafintervall oder per Taster
Nachtschlaf → Aufwachen zum Beginn der aktiven Stunden oder per Taster
```

---

## URLs

| Funktion | Adresse |
|---|---|
| Weboberfläche | `http://sopobihocam.fritz.box/` oder `http://sopobihocam.local/` |
| MJPEG-Stream | `http://sopobihocam.fritz.box:81/stream` |
| Einzelbild (JPEG) | `http://sopobihocam.fritz.box:81/jpg` |
| Zustand (JSON) | `http://sopobihocam.fritz.box/battery` |
| IR-Licht aus / an | `http://sopobihocam.fritz.box/led?brightness=0` bzw. `=100` |
| Nachtsicht aus / an | `http://sopobihocam.fritz.box/night?on=0` bzw. `=1` |
| Viewer-App | `http://<home-assistant>:8123/local/SopobihocamApp.html` |

`/battery` liefert Spannung, Ladestand in Prozent, Lade- und USB-Status, Nachtsicht, IR-Licht, Modus, Schlafintervall und aktive Stunden.

> Weboberfläche und Stream haben **kein Passwort**. Die Kamera gehört ins Heimnetz und nicht per Portfreigabe ins Internet.

---

## Software / Build

- **Arduino IDE** 2.3.5
- **ESP32 Board-Paket** 3.3.12
- **Board:** ESP32S3 Dev Module — PSRAM OPI, Flash 16 MB, Partition Scheme „8M with spiffs“, USB CDC On Boot aktiviert

### Abhängigkeiten

| Bibliothek | Version | Quelle |
|---|---|---|
| ReadyMail | 0.4.3 | Library Manager (Mobizt) |
| XPowersLib | 0.3.3 | Library Manager (Lewis He) |
| U8g2 | 2.36.19 | Library Manager (olikraus) |
| esp_camera, WiFi, WebServer, Preferences, ESPmDNS, LittleFS, Update | — | ESP32 Arduino Core |

### Kompilieren (Binary für OTA)

```bat
"C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe" ^
  compile ^
  --fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashMode=qio,FlashSize=16M,PartitionScheme=default_8MB,CDCOnBoot=cdc" ^
  --libraries "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\libraries" ^
  --output-dir "...\Sopobihocam\build" ^
  "...\Sopobihocam"
```

Binary danach unter `build\Sopobihocam.ino.bin` → Upload über die Weboberfläche (Reiter **System**).

---

## Projektstruktur

| Datei | Inhalt |
|---|---|
| `Sopobihocam.ino` | Hauptsketch: `setup()` Ablaufsteuerung, `loop()` Wartungsmodus und Schlaflogik |
| `config.h` | Board-Auswahl, Pins, Konstanten, Config-Struct |
| `pmu_manager.cpp` | AXP2101: Laden, Spannungsschienen, Akkuwerte |
| `oled_status.cpp` | OLED-Anzeige und BOOT-Taste |
| `camera_manager.ino` | OV2640-Start, Sensor-Einstellungen, Nachtsicht |
| `stream_server.cpp` | Port 81: `/stream` und `/jpg` |
| `web_ui.ino` | Port 80: Weboberfläche, Endpunkte, OTA |
| `wifi_manager.ino` | WLAN, Hotspot, mDNS |
| `time_manager.ino` | NTP, Zeit über den Schlaf hinweg, Nachtruhe |
| `sleep_manager.ino` | Abschalten, Deep Sleep, Weck-Taster |
| `health_check.ino` | Tägliche Status-Mail |
| `mail_sender.cpp` | SMTP: Warnmail, Status-Mail, Verbindungstest |
| `imap_receiver.cpp` | IMAP: Befehlsmail erkennen |
| `battery.ino` | Akkuspannung (LILYGO: vom AXP2101; Freenove: ADC) |
| `nvs_manager.ino` | Konfiguration laden und speichern |
| `logger.ino` | Protokoll auf LittleFS |
| `ir_led.ino` | IR-Licht (LILYGO: nur ein/aus) |
| `SopobihocamApp.html` | Viewer-App für Home Assistant |

---

## Lizenz

Privates Projekt – kein offizieller Lizenzrahmen. Freie Nutzung für private, nicht-kommerzielle Zwecke.
