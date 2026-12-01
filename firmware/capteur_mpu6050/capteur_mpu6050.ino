/*
  Capteur de mouvement GY-521 (MPU-6050) -> angles pour le jeu d'avion 3D
  -----------------------------------------------------------------------
  Câblage ESP32 (DevKit / WROOM) :
    VCC -> 3V3
    GND -> GND
    SCL -> GPIO22
    SDA -> GPIO21
  (Arduino Uno/Nano : VCC->5V, SCL->A5, SDA->A4 — le même code fonctionne.)

  Dans l'IDE Arduino : Outils > Type de carte > "ESP32 Dev Module".

  Le sketch envoie sur le port série (115200 bauds), ~50 fois par seconde :
      tangage,roulis        ex :  -12.40,8.75
  Les lignes qui commencent par '#' sont des messages d'information.

  Aucune bibliothèque à installer : on lit directement les registres du capteur.
*/

#include <Wire.h>

const uint8_t MPU = 0x68;      // adresse I2C (0x69 si la broche AD0 est à 5V)
const float ALPHA = 0.96;      // filtre complémentaire (gyro 96 % / accéléro 4 %)

float pitch = 0, roll = 0;     // angles en degrés
float gxOff = 0, gyOff = 0;    // dérive du gyroscope mesurée au démarrage
unsigned long lastMicros, lastSend;

bool lireCapteur(int16_t &ax, int16_t &ay, int16_t &az, int16_t &gx, int16_t &gy, int16_t &gz) {
  Wire.beginTransmission(MPU);
  Wire.write(0x3B);                         // premier registre : ACCEL_XOUT_H
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)MPU, 14) != 14) return false;
  ax = Wire.read() << 8 | Wire.read();
  ay = Wire.read() << 8 | Wire.read();
  az = Wire.read() << 8 | Wire.read();
  Wire.read(); Wire.read();                 // température (ignorée)
  gx = Wire.read() << 8 | Wire.read();
  gy = Wire.read() << 8 | Wire.read();
  gz = Wire.read() << 8 | Wire.read();
  return true;
}

void setup() {
  Serial.begin(115200);
#if defined(ESP32)
  Wire.begin(21, 22);        // SDA = GPIO21, SCL = GPIO22
  Wire.setClock(400000);     // I2C rapide (400 kHz)
  delay(500);                // laisser le temps au moniteur série de s'ouvrir
#else
  Wire.begin();
#endif

  // Réveiller le MPU-6050 (il démarre en mode veille)
  Wire.beginTransmission(MPU);
  Wire.write(0x6B);
  Wire.write(0);
  if (Wire.endTransmission(true) != 0) {
    while (true) {
      Serial.println("# ERREUR : capteur MPU-6050 introuvable. Verifiez le cablage SDA/SCL/VCC/GND.");
      delay(1000);
    }
  }
  Serial.println("# Capteur detecte. Calibration : NE PAS BOUGER le capteur...");

  // Mesure de la dérive du gyroscope (capteur immobile)
  int16_t ax, ay, az, gx, gy, gz;
  const int N = 300;
  for (int i = 0; i < N; i++) {
    lireCapteur(ax, ay, az, gx, gy, gz);
    gxOff += gx;
    gyOff += gy;
    delay(3);
  }
  gxOff /= N;
  gyOff /= N;

  // Angle de départ donné par l'accéléromètre
  lireCapteur(ax, ay, az, gx, gy, gz);
  roll  = atan2((float)ay, (float)az) * 180.0 / PI;
  pitch = atan2(-(float)ax, sqrt((float)ay * ay + (float)az * az)) * 180.0 / PI;

  Serial.println("# Pret !");
  lastMicros = micros();
  lastSend = millis();
}

void loop() {
  int16_t ax, ay, az, gx, gy, gz;
  if (!lireCapteur(ax, ay, az, gx, gy, gz)) {
    Serial.println("# ERREUR lecture capteur");
    delay(200);
    return;
  }

  unsigned long now = micros();
  float dt = (now - lastMicros) / 1000000.0;
  lastMicros = now;

  // Angles mesurés par l'accéléromètre (fiables à long terme, bruités)
  float accRoll  = atan2((float)ay, (float)az) * 180.0 / PI;
  float accPitch = atan2(-(float)ax, sqrt((float)ay * ay + (float)az * az)) * 180.0 / PI;

  // Vitesses angulaires du gyroscope en °/s (sensibilité ±250°/s -> 131 LSB/°/s)
  float gxRate = (gx - gxOff) / 131.0;
  float gyRate = (gy - gyOff) / 131.0;

  // Filtre complémentaire : réactif (gyro) et stable (accéléro)
  roll  = ALPHA * (roll  + gxRate * dt) + (1 - ALPHA) * accRoll;
  pitch = ALPHA * (pitch + gyRate * dt) + (1 - ALPHA) * accPitch;

  if (millis() - lastSend >= 20) {          // 50 envois par seconde
    lastSend = millis();
    Serial.print(pitch, 2);
    Serial.print(',');
    Serial.println(roll, 2);
  }
}
