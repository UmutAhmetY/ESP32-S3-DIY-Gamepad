#include <Arduino.h>
#include <Wire.h>

//74HC165 ESP32 CONNECTION PINS
const int PIN_PL = 15;
const int PIN_CP = 16;
const int PIN_Q7 = 38;

//BUTTON CONNECTIONS ON 74HC165
//second chip
const int BIT_BTN_LED_SWITCH = 7;
const int BIT_BTN_MENU = 6;
const int BIT_BTN_GUIDE = 5;
const int BIT_BTN_PROFILE = 4;
const int BIT_BTN_PADDLE4 = 3;
const int BIT_BTN_PADDLE3 = 2;
const int BIT_BTN_PADDLE2 = 1;
const int BIT_BTN_PADDLE1 = 0;
//first chip
const int BIT_LEFT = 15;
const int BIT_UP = 14;
const int BIT_BTN_A = 13;
const int BIT_BTN_X = 12;
const int BIT_DOWN = 11;
const int BIT_RIGHT = 10;
const int BIT_BTN_B = 9;
const int BIT_BTN_Y = 8;

//ANALOG AND DIGITAL INPUT PINS ON ESP32
const int PIN_BTN_VIEW = 42;
const int PIN_BTN_SHARE = 18;
const int PIN_RB = 21;
const int PIN_LB = 41;
const int PIN_HEAVY_RUMBLE_LED = 13;
const int PIN_LIGHT_RUMBLE_LED = 14;
const int PIN_CONTROLLER_LED = 39;
const int PIN_RT = 2;
const int PIN_LT = 1;

const int PIN_LVERT = 4;
const int PIN_LHORZ = 5;
const int PIN_LSEL = 11;
const int PIN_RVERT = 6;
const int PIN_RHORZ = 7;
const int PIN_RSEL = 40;

//gyroscope angles
float angleX = 0.0;
float angleY = 0.0;
float angleZ = 0.0;

//roll, pitch and yaw values
float roll = 0.0;
float pitch = 0.0;
float yaw = 0.0;

//accelerator roll and pitch values
float acceleratorRoll = 0.0;
float acceleratorPitch = 0.0;

unsigned long lastLoopTimer = 0;

bool adaptiveTriggerSensitivity = false; //adaptive trigger sensitivity status
int maxTriggerPercentage = 100; // adaptive trigger sensitivity ratio;

bool ledEnabled = true; //LED's current state
bool lastLedSwitchState = false; //button's previous loop state
unsigned long lastToggleTime = 0; //for debounce

const int PROFILE_COUNT = 3; //user's profile count
int currentProfile = 0; //user's current profile
bool lastProfileButtonState = false;
unsigned long lastProfileToggleTime = 0; //for debounce

//TURNS DEGREEE INTO 16 BIT VALUE
int16_t turnAngleInto16BitValue(float angle, float deadzone = 5.0f, float maxAngle = 60.0f) {

  if (abs(angle) < deadzone) return 0;
  float angleSign = (angle > 0) ? 1.0 : -1.0;

  float finalAngle = constrain(angle - (angleSign * deadzone), -(maxAngle - deadzone), maxAngle - deadzone);
  float ratio = finalAngle / (maxAngle - deadzone);
  return (int16_t)(ratio * 32767.0f);

}

int16_t turnJoystickInto16BitValue(int raw, float deadzone = 150) {
  int center = raw - 2048;

  if (abs(center) < deadzone)
    return 0;
  
  int sign = (center > 0) ? 1 : -1;
  int finalValue = abs(center) - deadzone;

  float ratio = finalValue / (2048 - deadzone);
  ratio = constrain(ratio, 0.0f, 1.0f);

  return (int16_t) (sign * ratio * 32767.0f);

}



//gives the exact number of tilt
int16_t readAndComposeFromMPU() {
  int16_t above = Wire.read();
  int16_t below = Wire.read();
  return (above << 8) | below;
}


float updateGyroValues(float currentAngle, float gyroRate, float dt) {

  return currentAngle + (gyroRate * dt);

}

uint16_t readButtonsOnExpander() {

  //takes a screenshot of buttons
  digitalWrite(PIN_PL, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_PL, HIGH);

  //reads 16 different buttons one by one
  uint16_t value = 0;
  for (int i = 0; i < 16; i++) {
    value = (value << 1) | digitalRead(PIN_Q7); // read first
    digitalWrite(PIN_CP, HIGH); //then send the signal
    delayMicroseconds(2);
    digitalWrite(PIN_CP, LOW);
    delayMicroseconds(2);
  }
  return value;
}

//sets the power of vibration motors (LED's power, in this simulation)
void setRumble(uint8_t heavy, uint8_t light) {

  analogWrite(PIN_LIGHT_RUMBLE_LED, light);
  analogWrite(PIN_HEAVY_RUMBLE_LED, heavy);

}


int setTriggerSensitivity(int realTriggerValue) {

  if (!adaptiveTriggerSensitivity || maxTriggerPercentage >= 100)
    return realTriggerValue;

  int safePercentage = constrain(maxTriggerPercentage, 1, 100);
  
  int maxTriggerValue = (4095 * safePercentage) / 100;

  int adaptivedValue =   map(realTriggerValue, 0, maxTriggerValue, 0, 4095);
  return constrain(adaptivedValue, 0, 4095);

}


void setup() {
  //wake up MPU6050
  Serial.begin(115200);
  Wire.begin(8, 9);
  Wire.beginTransmission(0x68);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);

  //esp32 pins
  pinMode(PIN_BTN_VIEW, INPUT_PULLUP);
  pinMode(PIN_BTN_SHARE, INPUT_PULLUP);
  pinMode(PIN_LB, INPUT_PULLUP);
  pinMode(PIN_RB, INPUT_PULLUP);
  pinMode(PIN_RSEL, INPUT_PULLUP);
  pinMode(PIN_LSEL, INPUT_PULLUP);
  pinMode(PIN_CONTROLLER_LED, OUTPUT);
  pinMode(PIN_HEAVY_RUMBLE_LED, OUTPUT);
  pinMode(PIN_LIGHT_RUMBLE_LED, OUTPUT);

  //expander pins
  pinMode(PIN_PL, OUTPUT);
  pinMode(PIN_CP, OUTPUT);
  pinMode(PIN_Q7, INPUT);
  digitalWrite(PIN_PL, HIGH);
  digitalWrite(PIN_CP, LOW);
  
  lastLoopTimer = millis();
}

void loop() {

  //loop timers
  unsigned long currentLoopTimer = millis();
  float dt = (currentLoopTimer - lastLoopTimer) / 1000.0f;
  lastLoopTimer = currentLoopTimer;

  Wire.beginTransmission(0x68);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(0x68, 6);

  if (Wire.available() >= 6) {

    float ax = (float)readAndComposeFromMPU();
    float ay = (float)readAndComposeFromMPU();
    float az = (float)readAndComposeFromMPU();

    //Serial.print(ax); Serial.print("  "); Serial.print(ay); Serial.print("  "); Serial.println(az);
    
    acceleratorRoll = atan2(ay, az) * (180.0 / PI);
    acceleratorPitch = atan2((float)-ax, sqrt(ay * ay + az * az)) * (180.0 / PI);

    
  }

  Wire.beginTransmission(0x68);
  Wire.write(0x43);
  Wire.endTransmission(false);
  Wire.requestFrom(0x68, 6);

  if (Wire.available() >= 6) {


    float gx = (float)readAndComposeFromMPU() / 131.0f;
    float gy = (float)readAndComposeFromMPU() / 131.0f;
    float gz = (float)readAndComposeFromMPU() / 131.0f;

    //Serial.print(); Serial.print("  "); Serial.print(); Serial.print("  "); Serial.println();

    angleX = updateGyroValues(angleX, gx, dt);
    angleY = updateGyroValues(angleY, gy, dt);
    angleZ = updateGyroValues(angleZ, gz, dt);
    angleZ = constrain(angleZ, -60.0f, 60.0f);

  }

  roll = (0.98 * angleX) + (0.02 * acceleratorRoll);
  angleX = roll;
  pitch = (0.98 * angleY) + (0.02 * acceleratorPitch);
  angleY = pitch;
  yaw = angleZ;
  

  //trigger readings
  int rtValue = setTriggerSensitivity(analogRead(PIN_RT));
  int ltValue = setTriggerSensitivity(analogRead(PIN_LT));

  //left joystick readings
  int leftJoystickVertValue = analogRead(PIN_LVERT);
  int leftJoystickHorzValue = analogRead(PIN_LHORZ);
  bool leftJoystickSel = !digitalRead(PIN_LSEL);

  //right joystick readings
  int rightJoystickVertValue = analogRead(PIN_RVERT);
  int rightJoystickHorzValue = analogRead(PIN_RHORZ);
  bool rightJoystickSel = !digitalRead(PIN_RSEL);

  int16_t leftJoystickVert = turnJoystickInto16BitValue(leftJoystickVertValue, 150);
  int16_t leftJoystickHorz = turnJoystickInto16BitValue(leftJoystickHorzValue, 150);
  int16_t rightJoystickVert = turnJoystickInto16BitValue(rightJoystickVertValue, 150);
  int16_t rightJoystickHorz = turnJoystickInto16BitValue(rightJoystickHorzValue, 150);

  //brightness adjustments
  int brightness1 = map(rtValue, 0, 4095, 0, 255);
  int brightness2 = map(ltValue, 0, 4095, 0, 255);
  int finalBrightness = max(brightness1, brightness2);


  //save button status in a uint16_t from expander
  uint16_t buttons = readButtonsOnExpander();

  //save every buttons' status in their variable
  bool btnLeft = (buttons >> BIT_LEFT) & 1;
  bool btnUp = (buttons >> BIT_UP) & 1;
  bool btnA = (buttons >> BIT_BTN_A) & 1;
  bool btnX = (buttons >> BIT_BTN_X) & 1;
  bool btnDown = (buttons >> BIT_DOWN) & 1;
  bool btnRight = (buttons >> BIT_RIGHT) & 1;
  bool btnB = (buttons >> BIT_BTN_B) & 1;
  bool btnY = (buttons >> BIT_BTN_Y) & 1;
  bool guideBtn = (buttons >> BIT_BTN_GUIDE) & 1;
  bool profileBtn = (buttons >> BIT_BTN_PROFILE) & 1;
  bool paddleBtn4 = (buttons >> BIT_BTN_PADDLE4) & 1;
  bool paddleBtn3 = (buttons >> BIT_BTN_PADDLE3) & 1;
  bool paddleBtn2 = (buttons >> BIT_BTN_PADDLE2) & 1;
  bool paddleBtn1 = (buttons >> BIT_BTN_PADDLE1) & 1;
  bool btnLedSwitch = (buttons >> BIT_BTN_LED_SWITCH) & 1;
  bool btnMenu = (buttons >> BIT_BTN_MENU) & 1;


  //esp32 button variables
  bool btnRB = !digitalRead(PIN_RB);
  bool btnLB = !digitalRead(PIN_LB);
  bool btnView = !digitalRead(PIN_BTN_VIEW);
  bool btnShare = !digitalRead(PIN_BTN_SHARE);


  //heavy and light rumble test before game testing
  int heavyPower = max(map(rtValue, 0, 4095, 0, 255), map(ltValue, 0, 4095, 0, 255));
  bool areSelectButtonsPressed = (rightJoystickSel || leftJoystickSel);
  int lightPower = (areSelectButtonsPressed == 1) ? 255 : 0;
  setRumble(heavyPower, lightPower);


  //toggle the LED when the led switch is pressed
  if (btnLedSwitch && !lastLedSwitchState && millis() - lastToggleTime > 50) {
    ledEnabled = !ledEnabled;
    lastToggleTime = millis();
  }
  lastLedSwitchState = btnLedSwitch;

  //adjust the controller led
  int controllerLed = (ledEnabled) ? 255 : 0;
  analogWrite(PIN_CONTROLLER_LED, controllerLed);

  if (profileBtn && !lastProfileButtonState && millis() - lastProfileToggleTime > 50) {
     currentProfile = (currentProfile + 1) % PROFILE_COUNT;
     lastProfileToggleTime = millis();
  }
  lastProfileButtonState = profileBtn;



  //button readings for testing outputs

  /*Serial.print("RT: "); Serial.print(rtValue);
  Serial.print("| RB: ");Serial.print(btnRB);
  Serial.print("| LT: "); Serial.print(ltValue);
  Serial.print("| LB: ");Serial.print(btnLB);
  Serial.print("| Y: "); Serial.print(btnY);
  Serial.print("| X: "); Serial.print(btnX);
  Serial.print("| A: "); Serial.print(btnA);
  Serial.print("| B: "); Serial.print(btnB);
  Serial.print("| Up: "); Serial.print(btnUp);
  Serial.print("| Down: "); Serial.print(btnDown);
  Serial.print("| Right: "); Serial.print(btnRight);
  Serial.print("| Left: "); Serial.print(btnLeft);
  Serial.print("| Pitch: "); Serial.print((int)turnAngleInto16BitValue(pitch));
  Serial.print("| Roll: "); Serial.print((int)turnAngleInto16BitValue(roll));
  Serial.print("| Yaw(derece): "); Serial.print((int)yaw);
  Serial.print("| Yaw(16 bit): "); Serial.println((int)turnAngleInto16BitValue(yaw));
  Serial.print("| View: "); Serial.print(btnView);
  Serial.print("| Share: "); Serial.print(btnShare);
  Serial.print("| Menu: "); Serial.print(btnMenu);
  Serial.print("| Led Switch: "); Serial.print(ledEnabled);
  Serial.print("| LJSEL: "); Serial.print(leftJoystickSel);
  Serial.print("| LJHORZ: "); Serial.print(leftJoystickHorz);
  Serial.print("| LJVERT: "); Serial.print(leftJoystickVert);
  Serial.print("| RJSEL: "); Serial.print(rightJoystickSel);
  Serial.print("| RJHORZ: "); Serial.print(rightJoystickHorz);
  Serial.print("| RJVERT: "); Serial.print(rightJoystickVert);
  Serial.print("| Guide: "); Serial.print(guideBtn);
  Serial.print("| Profile: "); Serial.print(currentProfile + 1);
  Serial.print("| Paddle 1: "); Serial.print(paddleBtn1);
  Serial.print("| Paddle 2: "); Serial.print(paddleBtn2);
  Serial.print("| Paddle 3: "); Serial.print(paddleBtn3);
  Serial.print("| Paddle 4: "); Serial.println(paddleBtn4);*/
  
  delay(20);
}