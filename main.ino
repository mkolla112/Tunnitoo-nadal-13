/*
 * Nimetus: Ruloo automatiseerimine
 * Kirjeldus: Ruloo langeb, kui väljas on liiga valge või kell on 21:00-07:00.
 *            Muul ajal tõuseb ruloo üles. Ülemine asend (0) leitakse
 *            magnetkontaktiga.
 * Autor: Martti Kollamaa
 * Kuupäev: 24.11.2026
 * Versioon: v2.0
 */

#include <WiFi.h>
#include <time.h>
#include <Wire.h>
#include <BH1750.h>
#include <TMCStepper.h>

// Sisendid ja väljundid
const int STEP_PIN = 15;    // -T4 STEP
const int DIR_PIN = 16;     // -T4 DIR
const int EN_PIN = 7;       // -T4 EN (LOW = draiver sees)
const int LIM_PIN = 13;     // -B4 magnetkontakt (aktiivne = LOW)

// Seaded
const float VALGUSE_PIIR = 20000;  // lux
const long MAX_SAMMUD = 32000;      // sammu ülevalt alla
const int SAMMU_VIIVE = 150;        // us (mootori kiirus)

TMC2209Stepper draiver(&Serial1, 0.11f, 1);  // -T4, UART-aadress 1
BH1750 valgusAndur;

long asukoht = 0;       // 0 = üleval, MAX_SAMMUD = all
bool kardinAll = false; // kas ruloo on all

// Mootor teeb ühe sammu
void teeSamm(bool alla) {
  digitalWrite(DIR_PIN, alla ? HIGH : LOW);
  digitalWrite(STEP_PIN, HIGH);
  delayMicroseconds(SAMMU_VIIVE);
  digitalWrite(STEP_PIN, LOW);
  delayMicroseconds(SAMMU_VIIVE);
}

// Ruloo langetamine
void langetaKardin() {
  while (asukoht < MAX_SAMMUD) {
    teeSamm(true); // 1 samm alla
    asukoht++;
  }
  kardinAll = true;
}

// Ruloo tostmine magnetkontaktini (nullpositsioon)
void tostaKardin() {
  while (digitalRead(LIM_PIN) == HIGH) {
    teeSamm(false); // 1 samm üles
  }
  asukoht = 0;
  kardinAll = false;
}

void setup() {
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(EN_PIN, OUTPUT);
  pinMode(LIM_PIN, INPUT); // pull-up takisti on plaadil
  digitalWrite(EN_PIN, LOW);

  // Valgusandur (I2C: SDA = IO8, SCL = IO9)
  Wire.begin(8, 9);
  valgusAndur.begin();

  // Draiver UART kaudu
  Serial1.begin(115200, SERIAL_8N1, 18, 17);
  draiver.begin();
  draiver.pdn_disable(true);
  draiver.toff(4);
  draiver.rms_current(1000, 0.3);
  draiver.microsteps(16);

  // WiFi ja kellaaeg (Eesti aeg)
  WiFi.begin("minu_wifi", "minu_parool");
  configTzTime("EET-2EEST,M3.5.0/3,M10.5.0/4", "pool.ntp.org");

  // Nullpositsiooni leidmine
  tostaKardin();
}

void loop() {
  float lux = valgusAndur.readLightLevel();
  int tund = -1;
  struct tm aeg;

  if (getLocalTime(&aeg, 50)) {
    tund = aeg.tm_hour;
  }

  bool oo = (tund >= 21 || (tund >= 0 && tund < 7));

  if (lux > VALGUSE_PIIR || oo) {
    if (!kardinAll) {
      langetaKardin();
    }
  } else {
    if (kardinAll) {
      tostaKardin();
    }
  }

  delay(1000);
}