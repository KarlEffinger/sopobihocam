# Sopobihocam – Anleitung

Für das LILYGO T-Camera S3 V1.6. Hardware und Verdrahtung stehen in der [README.md](README.md).

## 1. Erstinbetriebnahme

### Firmware hochladen (USB)

1. Arduino IDE 2.3.5 mit ESP32 Board-Paket 3.3.12 sowie den Bibliotheken ReadyMail, XPowersLib und U8g2 einrichten
2. Board per USB-C anschließen
3. Falls die Kamera schläft: **GPIO16 kurz auf GND legen** – erst dann erscheint der COM-Port
4. Serial Monitor **schließen**
5. Kompilieren und hochladen (Port ggf. anpassen). Der Befehl kompiliert zuerst; währenddessen die Weboberfläche geöffnet lassen, damit die Kamera nicht wieder einschläft und der COM-Port verschwindet:

```
"C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe" compile --fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashMode=qio,FlashSize=16M,PartitionScheme=default_8MB,CDCOnBoot=cdc" --libraries "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\libraries" --upload --port COM12 "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam"
```

> **Hinweis Pfade:** `<username>` durch den eigenen Windows-Benutzernamen ersetzen.

> **Falls der Upload nicht startet:** Download-Modus aktivieren: **BOOT** gedrückt halten → **RST** kurz drücken → **BOOT** loslassen → Upload starten. Dafür muss das Board zugänglich sein, also gegebenenfalls ausgebaut werden.

---

## 2. WLAN einrichten

Ohne hinterlegtes WLAN öffnet die Kamera einen eigenen Hotspot:

1. Kamera einschalten
2. Mit dem WLAN **`sopobihocam`** verbinden (ohne Passwort)
3. Im Browser `http://192.168.4.1` öffnen
4. Reiter **System** → Netzwerkname (SSID) und Passwort eintragen → **Speichern**
5. Die neuen Daten gelten **ab dem nächsten Start**: Kamera aus- und wieder einschalten. Alternativ die Seite schließen, warten, bis sie eingeschlafen ist, und GPIO16 kurz auf GND legen.

Das OLED zeigt während der Einrichtung `AP 192.168.4.1`.

> Die Seite **innerhalb von 2 Minuten** nach dem Einschalten öffnen, sonst schläft die Kamera ein und der Hotspot verschwindet. Dann GPIO16 kurz auf GND legen.

---

## 3. Weboberfläche aufrufen

- `http://sopobihocam.fritz.box` (FritzBox-Heimnetz)
- `http://sopobihocam.local` (mDNS)

Die Seite ist nur erreichbar, solange die Kamera wach ist:

| Situation | So kommst du auf die Seite |
|---|---|
| Sofort, in jedem Modus | **GPIO16 kurz auf GND legen** (Wartungsmodus) |
| Modus Intervall | Seite während einer Wachphase laden |
| Modus Täglich | Nur über den Wartungsmodus |

Solange die Seite offen ist, meldet sie sich regelmäßig bei der Kamera und hält sie wach.

---

## 4. Die Weboberfläche

Vier Reiter. Auf **Zeitplan**, **Mail** und **System** gibt es unten die Leiste **Speichern**. Schalter (IR-Licht, Nachtsicht, Intervall-Modus) wirken ohne „Speichern“.

### Live
| Element | Beschreibung |
|---|---|
| Live-Bild | Vorschau, läuft nur, solange dieser Reiter sichtbar ist |
| Infrarot-Licht | Ein/Aus; leuchtet im Wartungsmodus und im Modus Intervall, solange die Kamera wach ist. Das morgendliche Foto im Modus Täglich entsteht ohne IR-Licht |
| Nachtsicht | Belichtet länger: im Dunkeln heller, aber geringere Bildrate und unschärfer bei Bewegung |
| Zustand | Akku, Uhrzeit, Netz, WLAN-Signal, Modus |
| Stream in neuem Tab öffnen | Flüssiges Video |

### Zeitplan
| Feld | Beschreibung | Standard |
|---|---|---|
| Intervall-Modus | Schaltet zwischen Täglich und Intervall; gilt ab dem nächsten Aufwachen | aus |
| Warten auf Besucher | So lange bleibt die Kamera nach dem Aufwachen wach (5–120 s) | 15 s |
| Schlafdauer zwischen zwei Checks | 10–3600 s | 60 s |
| Aktiv ab / Aktiv bis | Aktive Stunden (0–23); „ab“ muss vor „bis“ liegen, sonst wird nicht gespeichert | 8 / 22 |
| Warnung unter (Volt) | Schwelle für die Akkuwarnung | 3,3 V |
| Warnung zurücksetzen | Erscheint nur, wenn die Warnung schon gesendet wurde | |

### Mail
| Feld | Beschreibung | Standard |
|---|---|---|
| Server, Port (SMTP) | Mailserver für den Versand | Port 465 |
| Benutzer, Passwort | Konto der Kamera; dieses Postfach wird auch auf Befehlsmails geprüft | |
| Empfänger | Ziel für Warnungen und Status-Mails | |
| Schnappschuss mitsenden | Foto an die Status-Mail anhängen | an |
| Protokoll mitsenden | Diagnoseprotokoll anhängen | aus |
| Verbindung testen | Prüft die SMTP-Anmeldung, ohne eine Mail zu senden | |
| Server, Port (IMAP) | Server für Befehlsmails | `imap.strato.de`, 993 |
| Betreff zum Umschalten auf Intervall | Betreff der Befehlsmail | `sopobihocam:aktiv` |

### System
| Element | Beschreibung |
|---|---|
| WLAN | Netzwerkname und Passwort; gelten ab dem nächsten Start |
| Diagnose | Größe des Protokolls, Herunterladen, Löschen |
| Firmware | Installierte Version, Update per `.bin`-Datei |

---

## 5. Stream anschauen

### Direkt im Browser
```
http://sopobihocam.fritz.box:81/stream
```

### Über die Viewer-App (Home Assistant)
Die Datei `SopobihocamApp.html` auf Home Assistant unter `/config/www/` ablegen.  
Aufruf: `http://<home-assistant>:8123/local/SopobihocamApp.html`

Mit `http` aufrufen, nicht mit `https` oder als lokale Datei, sonst bleibt das Bild leer.

Die App:
- Beim ersten Start im Zahnrad-Menü die **Kamera-Adresse** eintragen
- Zeigt Countdown, Nachtruhe oder „Täglicher Modus“, solange die Kamera schläft (Werte kommen aus der Kamera)
- Verbindet sich automatisch, sobald die Kamera aufwacht
- Zeigt Akkuspannung, Link zur Konfigurationsseite und „Verlassen“-Button
- Schaltet **IR-Licht** und **Nachtsicht**

---

## 6. Betriebsmodi

### Täglich (Werkszustand)

Die Kamera wacht **einmal pro Morgen** auf, sendet die Status-Mail, prüft das Postfach auf eine Befehlsmail und schläft bis zum nächsten Morgen. Stream und Weboberfläche gibt es hier nur im Wartungsmodus.  
Geeignet, solange noch kein Vogel eingezogen ist.

### Intervall

Die Kamera wacht in kurzen Abständen auf und wartet auf Besucher. Verbindet sich niemand, schläft sie wieder ein. Nachts schläft sie durch.  
Geeignet, wenn ein Vogel baut oder brütet und du live zuschauen willst.

### Umschalten

| Weg | Richtung | Hinweis |
|---|---|---|
| Schalter **Intervall-Modus** (Reiter Zeitplan) | beide | gilt ab dem nächsten Aufwachen |
| **BOOT-Taste** mindestens 3 s halten | beide | nur, während die Kamera im Wartungs- oder Intervall-Betrieb bereit ist; sie schläft danach sofort ein |
| Link **„→ Auf Intervall-Modus umschalten“** in der Status-Mail | Täglich → Intervall | öffnet das Mailprogramm mit ausgefülltem Empfänger und Betreff; Mail absenden. Wirkt erst am **nächsten** Morgen – sofort geht es per GPIO16 und Schalter |
| Eigene Mail an das Kamerakonto mit dem Betreff `sopobihocam:aktiv` (bzw. dem eingestellten) | Täglich → Intervall | wird beim nächsten morgendlichen Aufwachen gelesen |

---

## 7. Wartungsmodus

Im Wartungsmodus sind Weboberfläche und OLED an, unabhängig vom Betriebsmodus.

**Start**
- GPIO16 kurz auf GND legen (auch mitten in der Nacht)
- Kamera einschalten oder RST drücken

**Dauer**
- Mindestens **2 Minuten**
- Danach Ende, sobald keine Web-Verbindung und kein Stream mehr besteht (frühestens 30 s nach der letzten Anfrage, bei längerer Wartezeit „Warten auf Besucher“ entsprechend später)
- Ein erneuter Tasterdruck beginnt die 2 Minuten neu

**Danach** schläft die Kamera entsprechend dem Modus: Täglich bis zum Morgen, Intervall für das Schlafintervall (nachts bis zum Morgen).

**Gut zu wissen**
- Nach dem Wecken per Taster wird keine Status-Mail gesendet.
- Bei niedrigem Akku gibt es keinen Wartungsmodus.
- Bleibt der Kontakt an GPIO16 geschlossen, ist das Wecken per Taster bis zum nächsten zeitgesteuerten Aufwachen abgeschaltet.

---

## 8. Ablauf

```
Aufwachen
  │
  ├─ Akku unter der Warnschwelle?
  │     ├─ Noch keine Warnung gesendet → WLAN → Warn-Mail → Nachtschlaf
  │     └─ Warnung bereits gesendet    → Nachtschlaf
  │
  ├─ Taster oder Einschalten/Reset → Wartungsmodus (Abschnitt 7)
  │
  ├─ Modus Täglich
  │     Kamera → WLAN (kein WLAN: Nachtschlaf) → Uhrzeit → Status-Mail → Postfach
  │       ├─ Befehlsmail → auf Intervall umschalten → kurz schlafen
  │       └─ sonst → Nachtschlaf
  │
  └─ Modus Intervall
        Kamera → WLAN (kein WLAN: Hotspot, 10 min wach) → Uhrzeit
        → tagsüber einmal pro Tag Status-Mail → auf Besucher warten
          ├─ Stream oder offene Seite → wach bleiben
          └─ niemand → Kurzschlaf, nachts Nachtschlaf
```

Ist im Modus Täglich noch kein WLAN eingetragen, öffnet die Kamera den Hotspot, damit man sie einrichten kann.

---

## 9. Status-E-Mail und Akkuwarnung

### Status-Mail (einmal pro Tag, morgens)

Betreff „Sopobihocam: täglicher Status“, mit:

- Akkuspannung
- Anzahl der Stream-Verbindungen seit der letzten Mail
- Betriebsmodus
- Im Modus Täglich: Link zum Umschalten auf Intervall
- Optional: Schnappschuss
- Optional: Diagnoseprotokoll (`sopobihocam_log.txt`)

Voraussetzung sind SMTP-Daten und WLAN. Schlägt der Versand fehl, versucht es die Kamera beim nächsten Aufwachen erneut.

### Akkuwarnung

Fällt die Akkuspannung unter die Schwelle, sendet die Kamera einmal „Sopobihocam: Batteriespannung niedrig“ und schläft dann nur noch lang. Die Warnung wird wieder scharf, wenn die Spannung über der Schwelle liegt.

---

## 10. Anzeigen und Tasten

### OLED (nur im Wartungsmodus)

| Zeile | Inhalt |
|---|---|
| 1 | Betriebsmodus (`TAEGLICH` / `INTERVALL`) |
| 2 | IP-Adresse und WLAN-Signal, `AP 192.168.4.1` oder `kein WiFi` |
| 3 | Uhrzeit |
| 4 | Akkuspannung und Ladestand mit `lade`, `voll` oder `entl` (entlädt); ohne Akku `Kein Akku (USB)` |
| unten | letzte Statusmeldung |

Vor dem Einschlafen zeigt das Display einige Sekunden die Schlafdauer.

### Lade-LED

Die gelbe LED leuchtet, während der Akku geladen wird – auch im Deep Sleep, denn der AXP2101 lädt selbstständig.

### Tasten

| Taste | Wirkung |
|---|---|
| Taster an GPIO16 | Weckt die Kamera und startet den Wartungsmodus |
| BOOT kurz | Verlängert die Wachzeit |
| BOOT mindestens 3 s | Schaltet zwischen Täglich und Intervall um |
| RST | Neustart (startet den Wartungsmodus) |

> BOOT beim Einschalten oder Reset **nicht** gedrückt halten, sonst startet der Download-Modus.

---

## 11. Firmware-Update per OTA

### Firmware kompilieren

```
"C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe" compile --fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashMode=qio,FlashSize=16M,PartitionScheme=default_8MB,CDCOnBoot=cdc" --libraries "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\libraries" --output-dir "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam\build" "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam" && del /q "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam\build\*.bootloader.bin" "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam\build\*.partitions.bin" "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam\build\*.merged.bin" "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam\build\*.elf" "C:\Users\<username>\Nextcloud\Documents\Elektronikprojekte\Arduino\Sopobihocam\build\*.map"
```

Die fertige Datei liegt danach unter `build\Sopobihocam.ino.bin`.

### Hochladen

1. GPIO16 kurz auf GND legen und die Weboberfläche öffnen
2. Reiter **System** → **Firmware**
3. `Sopobihocam.ino.bin` auswählen → **Hochladen und neu starten**
4. Nach dem Upload startet die Kamera neu. Dieser Neustart führt **nicht** in den Wartungsmodus: Im Modus Täglich läuft der normale Morgenablauf, danach schläft sie.
5. Zur Kontrolle GPIO16 erneut auf GND legen und im Reiter **System** die Version prüfen

---

## 12. Diagnoseprotokoll

```
[T+12s|12.04.26 08:01:15] [NTP] Sync OK: 12.04.2026 08:01:15 (DE Lokalzeit)
[T+0s|--.--.-- --:--:--]  [BOOT] Reset – Grund: Brownout
```

- **Format**: `[T+Sekunden seit Start|Datum Uhrzeit]`; vor der ersten Zeitsynchronisation steht `--.--.-- --:--:--`
- **Reset-Grund**: Ursache eines Neustarts (Brownout, Watchdog, Absturz, Einschalten usw.)
- **Größe**: max. 200 KB; dann wird die ältere Hälfte verworfen
- **Herunterladen / Löschen**: Reiter **System**

---

## 13. Bekannte Einschränkungen

- **Deep Sleep = kein COM-Port**: Vor einem USB-Upload die Kamera per GPIO16 wecken.
- **Kein Passwort**: Weboberfläche und Stream sind für jeden im selben Netz offen. Keine Portfreigabe ins Internet einrichten.
- **Zeit nach Stromausfall**: Nach vollständigem Stromverlust fehlt die Uhrzeit bis zur nächsten WLAN-Verbindung; so lange greift die Nachtruhe nicht.
- **Uhr im Schlaf**: Der interne Taktgeber weicht um einige Prozent ab. Wacht die Kamera dadurch vor Beginn der aktiven Stunden auf, schläft sie ohne Status-Mail weiter. Geht die Uhr nach, kommt die Mail entsprechend später.
- **Bilder im Dunkeln**: Es treten Streifen auf, vor allem in schwach beleuchteten Ecken. Mehr Licht hilft; Nachtsicht hellt auf, beseitigt die Streifen aber nicht.
- **Kälte**: Der Akku hat keine Temperaturüberwachung (nicht unter 0 °C laden).
- **Stromverbrauch**: Auf diesem Board noch nicht gemessen.
