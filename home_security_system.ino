/*
 * ============================================================
 *  Arduino-Powered Home Security System
 *  Hardware : Arduino Uno (ATmega328P) + HC-SR04 + Laser
 *  Author   : Joshua Jose Pulickan
 *  Date     : 2024
 * ============================================================
 *
 *  Description:
 *  Dual-layer intrusion detection system combining:
 *  - HC-SR04 ultrasonic sensor (distance-based detection)
 *  - Laser + LDR beam-break detection
 *  Uses interrupt-driven logic on INT0 (D2) for laser break.
 *  Alerts streamed over UART at 9600 baud.
 *  Buzzer activated on intrusion detection.
 *
 *  Wiring:
 *  HC-SR04 TRIG  -> Arduino D9
 *  HC-SR04 ECHO  -> Arduino D10
 *  LDR output    -> Arduino D2  (INT0 — interrupt pin)
 *  Buzzer +      -> Arduino D8
 *  Laser VCC     -> Arduino 5V (via 100Ω resistor)
 *  Laser GND     -> Arduino GND
 * ============================================================
 */

// ── Pin Definitions ───────────────────────────────────────
#define TRIG_PIN        9
#define ECHO_PIN        10
#define LASER_INT_PIN   2     // INT0 — external interrupt
#define BUZZER_PIN      8
#define LED_PIN         13    // Onboard LED as visual alert

// ── Detection thresholds ──────────────────────────────────
#define DISTANCE_THRESHOLD_CM  100   // Alert if object < 100 cm
#define BUZZER_DURATION_MS     2000  // Buzzer on for 2 seconds

// ── System states ─────────────────────────────────────────
typedef enum {
  STATE_IDLE,
  STATE_ALERT_ULTRASONIC,
  STATE_ALERT_LASER
} SystemState;

volatile SystemState currentState = STATE_IDLE;
volatile bool        laserTripped  = false;
unsigned long        alertTimer    = 0;

// ─────────────────────────────────────────────────────────
// ISR: Fires when laser beam is broken (LDR sees low signal)
// INT0 configured as FALLING edge trigger
// ─────────────────────────────────────────────────────────
ISR(INT0_vect) {
  laserTripped = true;
  currentState = STATE_ALERT_LASER;
}

// ─────────────────────────────────────────────────────────
void setupExternalInterrupt() {
  // Configure INT0 (D2) as input with pull-up
  DDRD  &= ~(1 << DDD2);    // D2 as input
  PORTD |=  (1 << PORTD2);  // Enable pull-up resistor

  // Trigger on FALLING edge (beam broken = pin goes LOW)
  EICRA |=  (1 << ISC01);   // ISC01=1
  EICRA &= ~(1 << ISC00);   // ISC00=0  → falling edge

  // Enable INT0
  EIMSK |= (1 << INT0);

  // Enable global interrupts
  sei();
}

// ─────────────────────────────────────────────────────────
long measureDistanceCm() {
  // Send 10µs pulse on TRIG
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Measure ECHO pulse width (timeout = 30ms)
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) return 999;          // No echo = out of range
  return duration / 58L;                  // Convert to cm
}

// ─────────────────────────────────────────────────────────
void triggerAlert(const char* source) {
  digitalWrite(BUZZER_PIN, HIGH);
  digitalWrite(LED_PIN,    HIGH);
  alertTimer = millis();

  Serial.println("!!! INTRUSION DETECTED !!!");
  Serial.print("Source : ");
  Serial.println(source);
  Serial.print("Time   : ");
  Serial.print(millis());
  Serial.println(" ms since boot");
  Serial.println("----------------------------");
}

// ─────────────────────────────────────────────────────────
void clearAlert() {
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_PIN,    LOW);
  currentState = STATE_IDLE;
  Serial.println("[INFO] Alert cleared. System back to IDLE.");
}

// ─────────────────────────────────────────────────────────
void setup() {
  Serial.begin(9600);

  pinMode(TRIG_PIN,       OUTPUT);
  pinMode(ECHO_PIN,       INPUT);
  pinMode(BUZZER_PIN,     OUTPUT);
  pinMode(LED_PIN,        OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_PIN,    LOW);

  setupExternalInterrupt();

  Serial.println("========================================");
  Serial.println("  Home Security System — Joshua Jose P.");
  Serial.println("  ATmega328P | HC-SR04 + Laser/LDR");
  Serial.println("  System ARMED. Monitoring...");
  Serial.println("========================================");
}

// ─────────────────────────────────────────────────────────
void loop() {
  // ── Check laser interrupt flag ─────────────────────────
  if (laserTripped) {
    laserTripped = false;
    triggerAlert("LASER BEAM BROKEN");
  }

  // ── Poll ultrasonic sensor every 200ms ─────────────────
  static unsigned long lastSonarCheck = 0;
  if (millis() - lastSonarCheck >= 200) {
    lastSonarCheck = millis();
    long dist = measureDistanceCm();

    Serial.print("[SONAR] Distance: ");
    Serial.print(dist);
    Serial.println(" cm");

    if (dist < DISTANCE_THRESHOLD_CM && currentState == STATE_IDLE) {
      currentState = STATE_ALERT_ULTRASONIC;
      triggerAlert("ULTRASONIC — OBJECT TOO CLOSE");
    }
  }

  // ── Auto-clear alert after BUZZER_DURATION_MS ──────────
  if (currentState != STATE_IDLE) {
    if (millis() - alertTimer >= BUZZER_DURATION_MS) {
      clearAlert();
    }
  }
}
