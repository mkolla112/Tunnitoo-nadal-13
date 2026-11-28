/*
 * Nimetus: Ruloo automatiseerimine
 * Autor: Martti Kollamaa
 * Kuupäev: 24.11.2026
 * Versioon: v2.0
 *
 * Ruloo langetatakse, kui valgus ületab piiri 20 000 lux
 * või kellaaeg on vahemikus 21:00-07:00.
 */

#include <WiFi.h>
#include <time.h>
#include <Wire.h>
#include <BH1750.h>
#include <TMCStepper.h>

const int STEP_PIN = 15;
const int DIR_PIN = 16;
const int EN_PIN = 7;
const int LIM_PIN = 13;

const float VALGUSE_PIIR = 20000.0;
const long MAX_SAMMUD = 32000;
const int SAMMU_VIIVE_US = 150;

TMC2209Stepper draiver(&Serial1, 0.11f, 1);
BH1750 valgusAndur;

long asukoht = 0;
bool rulooAll = false;

void teeSamm(bool alla) {
  digitalWrite(DIR_PIN, alla ? HIGH : LOW);
  digitalWrite(STEP_PIN, HIGH);
  delayMicroseconds(SAMMU_VIIVE_US);
  digitalWrite(STEP_PIN, LOW);
  delayMicroseconds(SAMMU_VIIVE_US);
}

void langetaRuloo() {
  while (asukoht < MAX_SAMMUD) {
    teeSamm(true);
    asukoht++;
  }
  rulooAll = true;
}

void tostaRuloo() {
  while (digitalRead(LIM_PIN) == HIGH) {
    teeSamm(false);
  }
  asukoht = 0;
  rulooAll = false;
}

void setup() {
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(EN_PIN, OUTPUT);
  pinMode(LIM_PIN, INPUT);

  digitalWrite(EN_PIN, LOW);

  Wire.begin(8, 9);
  valgusAndur.begin();

  Serial1.begin(115200, SERIAL_8N1, 18, 17);
  draiver.begin();
  draiver.pdn_disable(true);
  draiver.toff(4);
  draiver.rms_current(1000, 0.3);
  draiver.microsteps(16);

  WiFi.begin("minu_wifi", "minu_parool");
  configTzTime("EET-2EEST,M3.5.0/3,M10.5.0/4", "pool.ntp.org");

  tostaRuloo();
}

void loop() {
  float lux = valgusAndur.readLightLevel();

  int tund = -1;
  struct tm aeg;
  if (getLocalTime(&aeg, 50)) {
    tund = aeg.tm_hour;
  }

  bool onOo = (tund >= 21 || (tund >= 0 && tund < 7));

  if (lux > VALGUSE_PIIR || onOo) {
    if (!rulooAll) {
      langetaRuloo();
    }
  } else {
    if (rulooAll) {
      tostaRuloo();
    }
  }

  delay(1000);
}
