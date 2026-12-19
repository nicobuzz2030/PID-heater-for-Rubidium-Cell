// ============================================================
//  RC Circuit – PID Controller
//  Wiring:
//    PWM output  → Pin 9  → 10kΩ → Node A
//    Node A      → 100µF  → GND
//    Node A      → A0 (analog input)
//
//  Serial commands (send from plotter):
//    P:<value>   → set Kp  (e.g. "P:12.6")
//    I:<value>   → set Ki  (e.g. "I:0.157")
//    D:<value>   → set Kd  (e.g. "D:0.039")
//    S:<value>   → set Setpoint 0-255 (e.g. "S:128")
//    R           → reset integrator
// ============================================================

// ---- Pins ----
const int PWM_PIN1    = 9;
const int PWM_PIN2    = 10;
const int SENSOR_PIN1 = A0;
const int SENSOR_PIN2 = A1;
const int SENSOR_PULSE1 = 12;
const int SENSOR_PULSE2 = 13;

// ---- PID Coefficients (from Z-N results) ----
// Replace these with your found values
float Kp1 = 300.0;
float Kp2 = 300.0;
float Ki = 1.0;
float Kd = 0.0;

// ---- Setpoint (0–255 scale) ----
float setpoint1 = 205.0;
float setpoint2 = 65.0;

// ---- PID state ----
float integral1      = 0.0;
float integral2     = 0.0;
float lastError1     = 0.0;
float lastError2    = 0.0;
float lastOutput1    = 0.0;
float lastOutput2    = 0.0;

// ---- Anti-windup clamp (integral limits) ----
const float INTEGRAL_MAX =  200.0;
const float INTEGRAL_MIN = -200.0;

// ---- Timing ----
const unsigned long SAMPLE_MS = 10;   // 100 Hz
unsigned long lastSampleTime  = 0;

// ---- Serial command buffer ----
String cmdBuffer = "";

// ============================================================
void setup() {
  Serial.begin(115200);
  pinMode(PWM_PIN1, OUTPUT);
  pinMode(PWM_PIN2, OUTPUT);
  analogWrite(PWM_PIN1, 0);
  analogWrite(PWM_PIN2, 0);
  delay(300);

  Serial.println("# RC Circuit PID Controller");
  Serial.println("# Commands: P:<val>  I:<val>  D:<val>  S:<val>  R");
  Serial.println("# Format: TIME_MS,SETPOINT,OUTPUT,ERROR,P_TERM,I_TERM,D_TERM,PWM,KP,KI,KD");
  Serial.println("TIME_MS,SETPOINT,OUTPUT,ERROR,P_TERM,I_TERM,D_TERM,PWM,KP,KI,KD");
}

// ============================================================
void loop() {
  // ---- Handle incoming serial commands ----
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      cmdBuffer.trim();
      if (cmdBuffer.length() > 0) handleCommand(cmdBuffer);
      cmdBuffer = "";
    } else {
      cmdBuffer += c;
    }
  }

  // ---- PID at fixed sample rate ----
  unsigned long now = millis();
  if (now - lastSampleTime < SAMPLE_MS) return;
  float dt = (now - lastSampleTime) / 1000.0;   // seconds
  lastSampleTime = now;

  // ---- Read sensor ----
  digitalWrite(SENSOR_PULSE1, HIGH);
  digitalWrite(SENSOR_PULSE2, HIGH);
  int   raw1    = analogRead(SENSOR_PIN1);
  int   raw2    = analogRead(SENSOR_PIN2);
  digitalWrite(SENSOR_PULSE1, LOW);
  digitalWrite(SENSOR_PULSE2, LOW);
  float output1 = 255.0 - raw1 * (255.0 / 1023.0);
  float output2 = 255.0 - raw2 * (255.0 / 1023.0);

  // ---- Compute error ----
  float error1 = setpoint1 - output1;
  float error2 = setpoint2 - output2;

  // ---- Proportional term ----
  float pTerm1 = Kp1 * error1;
  float pTerm2 = Kp2 * error2;

  // ---- Integral term with anti-windup ----
  integral1 += error1 * dt;
  integral2 += error2 * dt;
  integral1  = constrain(integral1, INTEGRAL_MIN, INTEGRAL_MAX);
  integral2  = constrain(integral2, INTEGRAL_MIN, INTEGRAL_MAX);
  float iTerm1 = Ki * integral1;
  float iTerm2 = Ki * integral2;

  // ---- Derivative term (on measurement, not error, to avoid derivative kick) ----
  float dTerm1 = -Kd * (output1 - lastOutput1) / dt;
  float dTerm2 = -Kd * (output2 - lastOutput2) / dt;
  lastOutput1  = output1;
  lastOutput2  = output2;

  // ---- Sum and clamp ----
  float pidOut1 = pTerm1 + iTerm1 + dTerm1;
  float pidOut2 = pTerm2 + iTerm2 + dTerm2;
  int   pwm1    = (int)constrain(pidOut1, 0, 255);
  int   pwm2    = (int)constrain(pidOut2, 0, 255);
  analogWrite(PWM_PIN1, pwm1);
  analogWrite(PWM_PIN2, pwm2);

  // ---- Log CSV ----
  Serial.print(now);        Serial.print(",");
  Serial.print(setpoint2,2); Serial.print(",");
  Serial.print(output2,2);   Serial.print(",");
  Serial.print(error2,2);    Serial.print(",");
  Serial.print(pTerm2,3);    Serial.print(",");
  Serial.print(iTerm2,3);    Serial.print(",");
  Serial.print(dTerm2,3);    Serial.print(",");
  Serial.print(pwm2);        Serial.print(",");
  Serial.print(Kp2,4);       Serial.print(",");
  Serial.print(Ki,6);       Serial.print(",");
  Serial.println(Kd,6);

  lastError1 = error1;
  lastError2 = error2;
}

// ============================================================
void handleCommand(String cmd) {
  cmd.toUpperCase();
  char type = cmd.charAt(0);
  float val = cmd.substring(2).toFloat();

  switch (type) {
    case 'P':
      Kp2 = val;
      Serial.print("# Kp set to "); Serial.println(Kp2, 4);
      break;
    case 'I':
      Ki = val;
      Serial.print("# Ki set to "); Serial.println(Ki, 6);
      break;
    case 'D':
      Kd = val;
      Serial.print("# Kd set to "); Serial.println(Kd, 6);
      break;
    case 'S':
      setpoint2 = constrain(val, 0, 255);
      Serial.print("# Setpoint set to "); Serial.println(setpoint2, 1);
      break;
    case 'R':
      integral2   = 0;
      lastError2  = 0;
      lastOutput2 = 0;
      Serial.println("# Integrator reset");
      break;
    default:
      Serial.print("# Unknown command: "); Serial.println(cmd);
  }
}
