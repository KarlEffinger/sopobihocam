// ============================================================
// PMU-Manager – AXP2101 auf dem LILYGO T-Camera S3 (V1.6/V1.7)
//
// Kapselt XPowersLib (bewusst .cpp: kein Arduino-Autoprototyping).
// Bietet nur einfache Typen nach außen (siehe config.h).
//
// Rails: ALDO1 1.8V (CAM DVDD), ALDO2 2.8V (CAM DVDD), ALDO4 3.0V (CAM AVDD)
//        ALDO3 = PIR, BLDO1 = Mikrofon (beide ungenutzt → aus)
//        DCDC1 = ESP32-S3 + OLED → NIEMALS abschalten
//        DCDC3 = 3.3V am 5-Pin-Erweiterungsstecker (IR-LED-Versorgung)
// ============================================================

#include "config.h"

#ifdef BOARD_LILYGO_TCAM_S3

#include <Arduino.h>
#include <Wire.h>
#define XPOWERS_CHIP_AXP2101
#include "XPowersLib.h"

static XPowersPMU pmu;
static bool pmuOk = false;

bool pmuInit() {
  Wire.begin(PMU_I2C_SDA, PMU_I2C_SCL);

  if (!pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, PMU_I2C_SDA, PMU_I2C_SCL)) {
    logLine("[PMU] AXP2101 nicht gefunden – fahre ohne PMU fort\n");
    pmuOk = false;
    return false;
  }
  pmuOk = true;

  // Ohne NTC am TS-Pin würde der Lader sonst gesperrt (LILYGO-Hinweis)
  pmu.disableTSPinMeasure();

  // Akku-Messung aktivieren (ersetzt den Spannungsteiler am ADC)
  pmu.enableBattDetection();
  pmu.enableBattVoltageMeasure();

  // Lader: Li-Ion 4.2V, 500 mA (2500-mAh-Zelle = 0,2C, schonend für Solar/Buck)
  pmu.setChargeTargetVoltage(XPOWERS_AXP2101_CHG_VOL_4V2);
  pmu.setChargerConstantCurr(XPOWERS_AXP2101_CHG_CUR_500MA);
  pmu.setVbusCurrentLimit(XPOWERS_AXP2101_VBUS_CUR_LIM_1000MA);

  // Ungenutzte Peripherie aus: PIR (ALDO3, bewusst deaktiviert – nicht einsehbar verbaut), Mikrofon (BLDO1)
  pmu.disableALDO3();
  pmu.disableBLDO1();
  // Kamera-Rails erst in pmuCameraPower(true) einschalten
  pmuCameraPower(false);
  // DCDC3 (3.3V Erweiterung/IR) erst bei Bedarf
  pmu.disableDC3();

  // OLED hängt an DCDC1 (nicht abschaltbar) → Display per Befehl aus (SSD1306 0xAE)
  Wire.beginTransmission(0x3C);
  Wire.write((uint8_t)0x00);   // Control byte: Kommando
  Wire.write((uint8_t)0xAE);   // Display OFF
  Wire.endTransmission();

  logLine("[PMU] AXP2101 OK, Laden 4.2V/500mA, VBUS-Limit 1000mA\n");
  return true;
}

void pmuCameraPower(bool on) {
  if (!pmuOk) return;
  if (on) {
    // Spannungen exakt wie LILYGO-Referenz (nicht ändern!)
    pmu.setALDO1Voltage(1800);  pmu.enableALDO1();   // CAM DVDD
    pmu.setALDO2Voltage(2800);  pmu.enableALDO2();   // CAM DVDD
    pmu.setALDO4Voltage(3000);  pmu.enableALDO4();   // CAM AVDD
    delay(50);                  // Rails einschwingen lassen
  } else {
    pmu.disableALDO1();
    pmu.disableALDO2();
    pmu.disableALDO4();
  }
}

void pmuIrSupply(bool on) {
  if (!pmuOk) return;
  if (on) {
    pmu.setDC3Voltage(3300);
    pmu.enableDC3();
  } else {
    pmu.disableDC3();
  }
}

float pmuBatteryVoltage() {
  if (!pmuOk) return 0.0f;
  // Erste ADC-Wandlung nach Kaltstart kann 0 liefern → kurz wiederholen
  for (int i = 0; i < 10; i++) {
    uint16_t mv = pmu.getBattVoltage();
    if (mv > 0) return mv / 1000.0f;
    delay(50);
  }
  return 0.0f;   // kein Akku erkannt (USB-Betrieb)
}

int pmuBatteryPercent() { return pmuOk ? pmu.getBatteryPercent() : -1; }
bool pmuIsCharging()    { return pmuOk && pmu.isCharging(); }
bool pmuVbusPresent()   { return pmuOk && pmu.isVbusIn(); }

#endif // BOARD_LILYGO_TCAM_S3
