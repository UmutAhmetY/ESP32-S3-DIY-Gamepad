#include <Arduino.h>
#include <Wire.h>

const int PIN_BTN_Y = 4;
const int PIN_BTN_X = 5;
const int PIN_BTN_A = 7;
const int PIN_BTN_B = 38;
const int PIN_LED = 6;
const int PIN_RT = 2;
const int PIN_LT = 1;
const int PIN_RB = 10;
const int PIN_LB = 3;
const int PIN_UP = 12;
const int PIN_RIGHT = 11;
const int PIN_LEFT = 13;
const int PIN_DOWN = 14;

int16_t aciyiDegereCevir(float aci, float deadzone = 5.0f, float maxAci = 60.0f) {

  if (abs(aci) < deadzone) return 0;
  float aciIsareti = (aci > 0) ? 1.0 : -1.0;

  float netAci = constrain(aci - (aciIsareti * deadzone), -(maxAci - deadzone), maxAci - deadzone);
  float oran = netAci / (maxAci - deadzone);
  return (int16_t)(oran * 32767.0f);

}


void setup() {
  Serial.begin(115200);
  Wire.begin(8, 9);
  Wire.beginTransmission(0x68);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);
  pinMode(PIN_BTN_Y, INPUT_PULLUP);
  pinMode(PIN_BTN_X, INPUT_PULLUP);
  pinMode(PIN_BTN_A, INPUT_PULLUP);
  pinMode(PIN_BTN_B, INPUT_PULLUP);
  pinMode(PIN_RB, INPUT_PULLUP);
  pinMode(PIN_LB, INPUT_PULLUP);
  pinMode(PIN_UP, INPUT_PULLUP);
  pinMode(PIN_DOWN, INPUT_PULLUP);
  pinMode(PIN_RIGHT, INPUT_PULLUP);
  pinMode(PIN_LEFT, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);

  
}

void loop() {
  Wire.beginTransmission(0x68);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(0x68, 6);

  int16_t egimX = (Wire.read() << 8) | Wire.read();
  int16_t egimY = (Wire.read() << 8) | Wire.read();
  int16_t egimZ = (Wire.read() << 8) | Wire.read();

  float ileriGeriYuvarlanmaAcisi = atan2((float)egimY, (float)egimZ) * (180.0 / PI);
  float sagSolYuvarlanmaAcisi = atan2((float)-egimX, sqrt((float)(egimY * egimY) + (float)(egimZ * egimZ))) * (180.0 / PI);

  int rtDegeri = analogRead(PIN_RT);
  int ltDegeri = analogRead(PIN_LT);
  int parlaklik1 = map(rtDegeri, 0, 4095, 0, 255);
  int parlaklik2 = map(ltDegeri, 0, 4095, 0, 255);
  int sonParlaklik = max(parlaklik1, parlaklik2);
  bool btnY = !(digitalRead(PIN_BTN_Y));
  bool btnX = !(digitalRead(PIN_BTN_X));
  bool btnA = !(digitalRead(PIN_BTN_A));
  bool btnB = !(digitalRead(PIN_BTN_B));
  bool btnRB = !(digitalRead(PIN_RB));
  bool btnLB = !(digitalRead(PIN_LB));
  bool btnUp = !(digitalRead(PIN_UP));
  bool btnDown = !(digitalRead(PIN_DOWN));
  bool btnRight = !(digitalRead(PIN_RIGHT));
  bool btnLeft = !(digitalRead(PIN_LEFT));

  if (btnX || btnY || btnA || btnB || btnRB || btnLB || btnUp || btnDown
    || btnRight || btnLeft) {

      sonParlaklik = 255;

  }
  analogWrite(PIN_LED, sonParlaklik);

  Serial.print("RT: "); Serial.print(rtDegeri);
  Serial.print("| RB: ");Serial.print(btnRB);
  Serial.print("| LT: "); Serial.print(ltDegeri);
  Serial.print("| LB: ");Serial.print(btnLB);
  Serial.print("| Y: "); Serial.print(btnY);
  Serial.print("| X: "); Serial.print(btnX);
  Serial.print("| A: "); Serial.print(btnA);
  Serial.print("| B: "); Serial.print(btnB);
  Serial.print("| Up: "); Serial.print(btnUp);
  Serial.print("| Down: "); Serial.print(btnDown);
  Serial.print("| Right: "); Serial.print(btnRight);
  Serial.print("| Left: "); Serial.print(btnLeft);
  Serial.print("| Roll: "); Serial.print((int)aciyiDegereCevir(ileriGeriYuvarlanmaAcisi));
  Serial.print("| Pitch: "); Serial.println((int)aciyiDegereCevir(sagSolYuvarlanmaAcisi));
  delay(300);
}