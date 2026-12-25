#include <Arduino.h>
#include <Wire.h>
#include <USB.h>
#include <USBHIDGamepad.h>

USBHIDGamepad Gamepad;

struct GamepadState {

  float roll = 0.0;
  float pitch = 0.0;
  float yaw = 0.0;

  //save every buttons' status in their variable
  bool btnLeft = false;
  bool btnUp = false;
  bool btnA = false;
  bool btnX = false;
  bool btnDown = false;
  bool btnRight = false;
  bool btnB = false;
  bool btnY = false;
  bool guideBtn = false;
  bool profileBtn = false;
  bool paddleBtn4 = false;
  bool paddleBtn3 = false;
  bool paddleBtn2 = false;
  bool paddleBtn1 = false;
  bool btnLedSwitch = false;
  bool btnMenu = false;
  bool btnRB = false;
  bool btnLB = false;
  bool btnView = false;
  bool btnShare = false;
  bool leftJoystickSel = false;
  bool rightJoystickSel = false;
  int16_t rtValue = 0;
  int16_t ltValue = 0;
  int16_t leftJoystickVert = 0;
  int16_t leftJoystickHorz = 0;
  int16_t rightJoystickVert = 0;
  int16_t rightJoystickHorz = 0;

};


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
float angleX = 0.0f;
float angleY = 0.0f;
float angleZ = 0.0f;

float gyroOffsetX = 0.0f;
float gyroOffsetY = 0.0f;
float gyroOffsetZ = 0.0f;

//accelerator roll and pitch values
float acceleratorRoll = 0.0;
float acceleratorPitch = 0.0;

unsigned long lastLoopTimer = 0;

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



//reads values from mpu and returns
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

enum ButtonPaddleBits: uint8_t {
  BTN_BIT_Y = 0,
  BTN_BIT_X = 1,
  BTN_BIT_A = 2,
  BTN_BIT_B = 3,
  BTN_BIT_LB = 4,
  BTN_BIT_RB = 5,
  BTN_BIT_MENU = 6,
  BTN_BIT_SHARE = 7,
  BTN_BIT_VIEW = 8,
  BTN_BIT_GUIDE = 9,
  BTN_BIT_R3 = 10,
  BTN_BIT_L3 = 11,
  BTN_BIT_PADDLE1 = 12,
  BTN_BIT_PADDLE2 = 13,
  BTN_BIT_PADDLE3 = 14,
  BTN_BIT_PADDLE4 = 15,
  BTN_BIT_NONE = 255 // no assignment
};


struct ProfileConfig {

  uint8_t paddle1 = 0;
  uint8_t paddle2 = 0;
  uint8_t paddle3 = 0;
  uint8_t paddle4 = 0;
  bool adaptiveTriggerSensitivity = 0;
  int maxTriggerPercentage = 100;

};

ProfileConfig profiles[PROFILE_COUNT] = {
  //profile 1
  {BTN_BIT_Y, BTN_BIT_NONE, BTN_BIT_NONE, BTN_BIT_NONE, false, 100},
  //profile 2
  {BTN_BIT_X, BTN_BIT_NONE, BTN_BIT_NONE, BTN_BIT_NONE, false, 100},
  //profile 3
  {BTN_BIT_NONE, BTN_BIT_NONE, BTN_BIT_NONE, BTN_BIT_NONE, false, 100}
};


//sets the real or adaptive trigger sensitivity
int setTriggerSensitivity(int realTriggerValue) {

  const ProfileConfig& pc = profiles[currentProfile];
  //if adaptive trigger setting is turned on
  if (!pc.adaptiveTriggerSensitivity || pc.maxTriggerPercentage >= 100)
    return realTriggerValue;

  int safePercentage = constrain(pc.maxTriggerPercentage, 1, 100);
  
  int maxTriggerValue = (4095 * safePercentage) / 100;

  //calculate the adaptived value and return it
  int adaptivedValue =   map(realTriggerValue, 0, maxTriggerValue, 0, 4095);
  return constrain(adaptivedValue, 0, 4095);

}

//prints test lines
void printTestLines(const GamepadState& gp) {

  //button readings for testing outputs
  Serial.print("RT: "); Serial.print(gp.rtValue);
  Serial.print("| RB: ");Serial.print(gp.btnRB);
  Serial.print("| LT: "); Serial.print(gp.ltValue);
  Serial.print("| LB: ");Serial.print(gp.btnLB);
  Serial.print("| Y: "); Serial.print(gp.btnY);
  Serial.print("| X: "); Serial.print(gp.btnX);
  Serial.print("| A: "); Serial.print(gp.btnA);
  Serial.print("| B: "); Serial.print(gp.btnB);
  Serial.print("| Up: "); Serial.print(gp.btnUp);
  Serial.print("| Down: "); Serial.print(gp.btnDown);
  Serial.print("| Right: "); Serial.print(gp.btnRight);
  Serial.print("| Left: "); Serial.print(gp.btnLeft);
  Serial.print("| Pitch: "); Serial.print((int)turnAngleInto16BitValue(gp.pitch));
  Serial.print("| Roll: "); Serial.print((int)turnAngleInto16BitValue(gp.roll));
  Serial.print("| Yaw(derece): "); Serial.print((int)gp.yaw);
  Serial.print("| Yaw(16 bit): "); Serial.print((int)turnAngleInto16BitValue(gp.yaw));
  Serial.print("| View: "); Serial.print(gp.btnView);
  Serial.print("| Share: "); Serial.print(gp.btnShare);
  Serial.print("| Menu: "); Serial.print(gp.btnMenu);
  Serial.print("| Led Switch: "); Serial.print(ledEnabled);
  Serial.print("| LJSEL: "); Serial.print(gp.leftJoystickSel);
  Serial.print("| LJHORZ: "); Serial.print(gp.leftJoystickHorz);
  Serial.print("| LJVERT: "); Serial.print(gp.leftJoystickVert);
  Serial.print("| RJSEL: "); Serial.print(gp.rightJoystickSel);
  Serial.print("| RJHORZ: "); Serial.print(gp.rightJoystickHorz);
  Serial.print("| RJVERT: "); Serial.print(gp.rightJoystickVert);
  Serial.print("| Guide: "); Serial.print(gp.guideBtn);
  Serial.print("| Profile: "); Serial.print(currentProfile + 1);
  Serial.print("| Paddle 1: "); Serial.print(gp.paddleBtn1);
  Serial.print("| Paddle 2: "); Serial.print(gp.paddleBtn2);
  Serial.print("| Paddle 3: "); Serial.print(gp.paddleBtn3);
  Serial.print("| Paddle 4: "); Serial.println(gp.paddleBtn4);
  
}


//reads and saves buttons into structure
void readButtons(GamepadState& gp) {

  //save button status in a uint16_t from expander
  uint16_t buttons = readButtonsOnExpander();


  //74HC165 shift register readings
  gp.btnLeft = (buttons >> BIT_LEFT) & 1;
  gp.btnUp = (buttons >> BIT_UP) & 1;
  gp.btnA = (buttons >> BIT_BTN_A) & 1;
  gp.btnX = (buttons >> BIT_BTN_X) & 1;
  gp.btnDown = (buttons >> BIT_DOWN) & 1;
  gp.btnRight = (buttons >> BIT_RIGHT) & 1;
  gp.btnB = (buttons >> BIT_BTN_B) & 1;
  gp.btnY = (buttons >> BIT_BTN_Y) & 1;
  gp.guideBtn = (buttons >> BIT_BTN_GUIDE) & 1;
  gp.profileBtn = (buttons >> BIT_BTN_PROFILE) & 1;
  gp.paddleBtn4 = (buttons >> BIT_BTN_PADDLE4) & 1;
  gp.paddleBtn3 = (buttons >> BIT_BTN_PADDLE3) & 1;
  gp.paddleBtn2 = (buttons >> BIT_BTN_PADDLE2) & 1;
  gp.paddleBtn1 = (buttons >> BIT_BTN_PADDLE1) & 1;
  gp.btnLedSwitch = (buttons >> BIT_BTN_LED_SWITCH) & 1;
  gp.btnMenu = (buttons >> BIT_BTN_MENU) & 1;


  //esp32 button variables
  gp.btnRB = !digitalRead(PIN_RB);
  gp.btnLB = !digitalRead(PIN_LB);
  gp.btnView = !digitalRead(PIN_BTN_VIEW);
  gp.btnShare = !digitalRead(PIN_BTN_SHARE);

}

//reads and saves triggers and joysticks into structure
void readJoysticksAndTriggers(GamepadState& gp) {

  //trigger readings
  gp.rtValue = setTriggerSensitivity(analogRead(PIN_RT));
  gp.ltValue = setTriggerSensitivity(analogRead(PIN_LT));

  //left joystick readings
  int leftJoystickVertValue = analogRead(PIN_LVERT);
  int leftJoystickHorzValue = analogRead(PIN_LHORZ);
  gp.leftJoystickSel = !digitalRead(PIN_LSEL);

  //right joystick readings
  int rightJoystickVertValue = analogRead(PIN_RVERT);
  int rightJoystickHorzValue = analogRead(PIN_RHORZ);
  gp.rightJoystickSel = !digitalRead(PIN_RSEL);

  //filters deadzone and saves the real value
  gp.leftJoystickVert = turnJoystickInto16BitValue(leftJoystickVertValue, 150);
  gp.leftJoystickHorz = turnJoystickInto16BitValue(leftJoystickHorzValue, 150);
  gp.rightJoystickVert = turnJoystickInto16BitValue(rightJoystickVertValue, 150);
  gp.rightJoystickHorz = turnJoystickInto16BitValue(rightJoystickHorzValue, 150);

}

//updates LED's and rumble motors
void updateOutputs(const GamepadState& gp) {

  //heavy and light rumble test before game testing
  int heavyPower = max(map(gp.rtValue, 0, 4095, 0, 255), map(gp.ltValue, 0, 4095, 0, 255));
  bool areSelectButtonsPressed = (gp.rightJoystickSel || gp.leftJoystickSel);
  int lightPower = (areSelectButtonsPressed == 1) ? 255 : 0;
  setRumble(heavyPower, lightPower);


  //toggle the LED when the led switch is pressed
  if (gp.btnLedSwitch && !lastLedSwitchState && millis() - lastToggleTime > 50) {
    ledEnabled = !ledEnabled;
    lastToggleTime = millis();
  }
  lastLedSwitchState = gp.btnLedSwitch;

  //adjust the controller led
  int controllerLed = (ledEnabled) ? 255 : 0;
  analogWrite(PIN_CONTROLLER_LED, controllerLed);

}


void calibrateIMU() {
  const int sampleCount = 200;
  int validSamples = 0;

  gyroOffsetX = 0.0f;
  gyroOffsetY = 0.0f;
  gyroOffsetZ = 0.0f;

  for (int i = 0; i < sampleCount; i++)
  {
    Wire.beginTransmission(0x68);
    Wire.write(0x43);
    Wire.endTransmission(false);
    Wire.requestFrom(0x68, 6);

    if (Wire.available() >= 6) {
      gyroOffsetX += (float) readAndComposeFromMPU() / 131.0f;
      gyroOffsetY += (float) readAndComposeFromMPU() / 131.0f;
      gyroOffsetZ += (float) readAndComposeFromMPU() / 131.0f;
      validSamples++;
    }
    delay(5);
  }

  if (validSamples > 0) {
    gyroOffsetX /= validSamples;
    gyroOffsetY /= validSamples;
    gyroOffsetZ /= validSamples;
  }
  
}

//reads and saves gyroscope and accelerator
void readIMU(GamepadState& gp, float dt) {

  //takes accelerator values
  Wire.beginTransmission(0x68);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(0x68, 6);

  if (Wire.available() >= 6) {

    //reads accelerator values
    float ax = (float)readAndComposeFromMPU();
    float ay = (float)readAndComposeFromMPU();
    float az = (float)readAndComposeFromMPU();
    
    //saves roll and pitch values into variables via formulas
    acceleratorRoll = atan2(ay, az) * (180.0 / PI);
    acceleratorPitch = atan2((float)-ax, sqrt(ay * ay + az * az)) * (180.0 / PI);

    
  }

  //takes gyro values
  Wire.beginTransmission(0x68);
  Wire.write(0x43);
  Wire.endTransmission(false);
  Wire.requestFrom(0x68, 6);

  if (Wire.available() >= 6) {

    //reads gyro values
    float gx = (float)readAndComposeFromMPU() / 131.0f;
    float gy = (float)readAndComposeFromMPU() / 131.0f;
    float gz = (float)readAndComposeFromMPU() / 131.0f;

    //offset calibration adjustments
    gx -= gyroOffsetX;
    gy -= gyroOffsetY;
    gz -= gyroOffsetZ;

    //yaw deadzone: 0.5 degree
    if (fabsf(gz) < 0.5f) gz = 0.0f;
    
    //updates gyro values
    angleX = updateGyroValues(angleX, gx, dt);
    angleY = updateGyroValues(angleY, gy, dt);
    angleZ = updateGyroValues(angleZ, gz, dt);
    angleZ = constrain(angleZ, -60.0f, 60.0f);

  }

  //saves real roll, pitch and yaw values with trust ratio: %98 trust to gyro, %2 trust to accelerator
  gp.roll = (0.98 * angleX) + (0.02 * acceleratorRoll);
  angleX = gp.roll;
  gp.pitch = (0.98 * angleY) + (0.02 * acceleratorPitch);
  angleY = gp.pitch;
  gp.yaw = angleZ;

}

//changes profile
void changeProfile(const GamepadState& gp) {

  if (gp.profileBtn && !lastProfileButtonState && millis() - lastProfileToggleTime > 50) {
    currentProfile = (currentProfile + 1) % PROFILE_COUNT;
    lastProfileToggleTime = millis();
  }
  lastProfileButtonState = gp.profileBtn;

}


#if ARDUINO_USB_MODE == 0
void sendGamepadReport(const GamepadState& gp) {

  //joystick values
  int8_t lx = map(gp.leftJoystickHorz, -32767, 32767, -127, 127);
  int8_t ly = map(gp.leftJoystickVert, -32767, 32767, -127, 127);
  int8_t rx = map(gp.rightJoystickHorz, -32767, 32767, -127, 127);
  int8_t ry = map(gp.rightJoystickVert, -32767, 32767, -127, 127);

  //triggers
  int8_t lt = map(gp.ltValue, 0, 4095, -127, 127);
  int8_t rt = map(gp.rtValue, 0, 4095, -127, 127);

  //defining d-pad hats 
  uint8_t hat = HAT_CENTER;
  if (gp.btnUp && gp.btnRight) hat = HAT_UP_RIGHT;
  else if (gp.btnUp && gp.btnLeft) hat = HAT_UP_LEFT;
  else if (gp.btnDown && gp.btnRight) hat = HAT_DOWN_RIGHT;
  else if (gp.btnDown && gp.btnLeft) hat = HAT_DOWN_LEFT;
  else if (gp.btnUp) hat = HAT_UP;
  else if (gp.btnDown) hat = HAT_DOWN;
  else if (gp.btnRight) hat = HAT_RIGHT;
  else if (gp.btnLeft) hat = HAT_LEFT;
  
  
  //saving button status in a 32-bit uint variable
  uint32_t buttons32bit = 0;
  if (gp.btnY) buttons32bit |= (1UL << BTN_BIT_Y);
  if (gp.btnX) buttons32bit |= (1UL << BTN_BIT_X);
  if (gp.btnA) buttons32bit |= (1UL << BTN_BIT_A);
  if (gp.btnB) buttons32bit |= (1UL << BTN_BIT_B);
  if (gp.btnLB) buttons32bit |= (1UL << BTN_BIT_LB);
  if (gp.btnRB) buttons32bit |= (1UL << BTN_BIT_RB);
  if (gp.btnMenu) buttons32bit |= (1UL << BTN_BIT_MENU);
  if (gp.btnShare) buttons32bit |= (1UL << BTN_BIT_SHARE);
  if (gp.btnView) buttons32bit |= (1UL << BTN_BIT_VIEW);
  if (gp.guideBtn) buttons32bit |= (1UL << BTN_BIT_GUIDE);
  if (gp.paddleBtn1) buttons32bit |= (1UL << BTN_BIT_PADDLE1);
  if (gp.paddleBtn2) buttons32bit |= (1UL << BTN_BIT_PADDLE2);
  if (gp.paddleBtn3) buttons32bit |= (1UL << BTN_BIT_PADDLE3);
  if (gp.paddleBtn4) buttons32bit |= (1UL << BTN_BIT_PADDLE4);
  if (gp.rightJoystickSel) buttons32bit |= (1UL << BTN_BIT_R3);
  if (gp.leftJoystickSel) buttons32bit |= (1UL << BTN_BIT_L3);

  const ProfileConfig& activeProfile = profiles[currentProfile];

  if (gp.paddleBtn1 && activeProfile.paddle1 < 32) buttons32bit |= (1UL << activeProfile.paddle1);
  if (gp.paddleBtn2 && activeProfile.paddle2 < 32) buttons32bit |= (1UL << activeProfile.paddle2);
  if (gp.paddleBtn3 && activeProfile.paddle3 < 32) buttons32bit |= (1UL << activeProfile.paddle3);
  if (gp.paddleBtn4 && activeProfile.paddle4 < 32) buttons32bit |= (1UL << activeProfile.paddle4);

  //sending data
  Gamepad.send(lx, ly, rx, ry, lt, rt, hat, buttons32bit);

}
#endif


void setup() {

  Gamepad.begin();
  USB.begin();
  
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

  GamepadState gp;

  //loop timers
  unsigned long currentLoopTimer = millis();
  float dt = (currentLoopTimer - lastLoopTimer) / 1000.0f;
  lastLoopTimer = currentLoopTimer;

  calibrateIMU();
  readIMU(gp, dt);
  readButtons(gp);
  readJoysticksAndTriggers(gp);
  changeProfile(gp);
  updateOutputs(gp);


  
  #if ARDUINO_USB_MODE == 0
    sendGamepadReport(gp);
  #endif

  //can be used if the gamepad needs to be tested
  //printTestLines(gp);

  //delay will be deleted in hardware process
  delay(20);
}