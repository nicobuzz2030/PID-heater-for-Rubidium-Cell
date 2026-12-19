// =====================CURRENT_PIN=======================================
//  RC Circuit – Ziegler-Nichols Ku Finder
//  Wiring:
//    PWM output  → Pin 9  → 10kΩ → Node A
//    Node A      → 100µF  → GND
//    Node A      → A0 (analog input)
//  Setpoint is held at a fixed voltage target (128/255 ≈ 50%)
//  Kp is slowly ramped up until oscillation is detected.
// ============================================================

// ---- Pin definitions ----
const int PWM_PIN     = 10;    // Must be a PWM-capable pin
const int CURRENT_PIN  = A1;   // Reads voltage across capacitor
const int SENSOR_PIN = 13;

// ---- Setpoint (0–255 maps to 0–5V) ----
const float SETPOINT  = 46.0;  // Target ~2.5V (mid-rail)

// Constant
const float resistor = 1000.0;

// ---- Kp sweep parameters ----
float  kp             = 300.0;    // Start with zero gain
const float KP_STEP   = 0.5;   // Increment per sweep step
const float KP_MAX    = 500.0;   // Safety ceiling
const float KP_HOLD   = 2000;   // ms to hold each Kp before stepping

// ---- Oscillation detection ----
// We look for repeated zero-crossings of the error signal.
// If crossings happen faster than OSCILLATION_PERIOD_MAX ms
// and we see at least MIN_CROSSINGS in a window, flag it.
const int   MIN_CROSSINGS        = 6;
const float OSCILLATION_WIN_MS   = 3000.0;  // detection window
const float MIN_PERIOD_MS        = 500.0;    // ignore noise (< 20 ms period)

// ---- Globals ----
float   lastError        = 0;
int     crossingCount    = 0;
unsigned long firstCrossTime  = 0;
unsigned long lastCrossTime   = 0;
unsigned long stepStartTime   = 0;
bool    oscillationFound = false;
float   ku               = 0;
float   pu_ms            = 0;

#include <math.h>

// ============================================================
void setup() {
  Serial.begin(115200);
  pinMode(PWM_PIN, OUTPUT);
  pinMode(SENSOR_PIN, OUTPUT);
  analogWrite(PWM_PIN, 0);
  digitalWrite(SENSOR_PIN, LOW);
  delay(500);

  Serial.println("# RC Circuit Ku Finder – Ziegler-Nichols");
  Serial.println("# Format: TIME_MS, KP, SETPOINT, OUTPUT, ERROR");
  Serial.println("TIME_MS,KP,SETPOINT,OUTPUT,ERROR");

  stepStartTime = millis();
}

// ============================================================
void loop() {
  static bool first = true;
  if (oscillationFound) {
    // Hold last state, keep printing so plotter can capture final waveform
    unsigned long t = millis();
    digitalWrite(SENSOR_PIN, HIGH);
    int   raw    = analogRead(CURRENT_PIN);
    float out = 255.0 - raw * (255.0 / 1023.0);   // scale to 0-255
    float err  = SETPOINT - out;
    digitalWrite(SENSOR_PIN, LOW);
    int pwm   = constrain((int)(ku * err), 0, 255);
    analogWrite(PWM_PIN, pwm);

    Serial.print(t);        Serial.print(",");
    Serial.print(ku, 3);    Serial.print(",");
    Serial.print(SETPOINT); Serial.print(",");
    Serial.print(out, 2);   Serial.print(",");
    Serial.println(err, 2);
    delay(10);
    return;
  }

  unsigned long now = millis();

  // ---------- Read sensor ----------
  digitalWrite(SENSOR_PIN, HIGH);
  int   raw    = analogRead(CURRENT_PIN);
  float output = 255.0 - raw * (255.0 / 1023.0);   // scale to 0-255
  float error  = SETPOINT - output;
  digitalWrite(SENSOR_PIN, LOW);

  // ---------- Apply proportional control ----------
  int pwm = constrain((int)(kp * error), 0, 255);
  analogWrite(PWM_PIN, pwm);

  // ---------- Log to serial ----------
  Serial.print(now);        Serial.print(",");
  Serial.print(kp, 3);      Serial.print(",");
  Serial.print(SETPOINT);   Serial.print(",");
  Serial.print(output, 2);  Serial.print(",");
  Serial.println(error, 2);

  // ---------- Zero-crossing detection ----------
  if ((error > 0 && lastError < 0) || (error < 0 && lastError > 0)) {
    unsigned long dt = now - lastCrossTime;

    if (dt > MIN_PERIOD_MS) {   // ignore noise
      if (crossingCount == 0) {
        firstCrossTime = now;
        crossingCount  = 1;
      } else {
        crossingCount++;
      }
      lastCrossTime = now;

      // Check if we've accumulated enough crossings in the window
      float windowElapsed = (float)(now - firstCrossTime);
      if (crossingCount >= MIN_CROSSINGS && windowElapsed < OSCILLATION_WIN_MS) {
        // Oscillation detected!
        oscillationFound = true;
        ku    = kp;
        // Period ≈ 2 × average half-period
        pu_ms = 2.0 * windowElapsed / (float)(crossingCount - 1);

        Serial.println("# =============================================");
        Serial.print("# OSCILLATION DETECTED!  Ku = "); Serial.println(ku, 3);
        Serial.print("# Pu = "); Serial.print(pu_ms, 1); Serial.println(" ms");
        Serial.println("# Z-N PID Coefficients:");
        Serial.print("#   Kp = "); Serial.println(0.6  * ku, 4);
        Serial.print("#   Ki = "); Serial.println(pu_ms / 2000.0, 6);  // /2 then /1000 for ms→s
        Serial.print("#   Kd = "); Serial.println((pu_ms / 8.0) / 1000.0, 6);
        Serial.println("# =============================================");
        return;
      }
    }
  }
  lastError = error;

  // ---------- Step up Kp every KP_HOLD ms ----------
  if ((now - stepStartTime) > KP_HOLD) {
    kp += KP_STEP;
    stepStartTime = now;
    crossingCount = 0;   // reset crossing counter for new Kp level
    firstCrossTime = 0;

    if (kp > KP_MAX) {
      Serial.println("# WARNING: Kp ceiling reached without detecting oscillation.");
      Serial.println("# Try increasing KP_MAX or check your wiring.");
      kp = KP_MAX;
    }
  }

  delay(10);  // 100 Hz sample rate
}
