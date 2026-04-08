// ============================================================
// Nerf Bullet Chronograph
// Two IR sensors spaced a fixed distance apart
// Sensor 1 = START  |  Sensor 2 = STOP
// ============================================================

const int SENSOR_PIN_1 = 2;       // IR sensor 1 (START) — digital pin 2
const int SENSOR_PIN_2 = 3;       // IR sensor 2 (STOP)  — digital pin 3
const int LED_PIN      = 13;      // Built-in LED for visual feedback

// *** SET THIS to your actual sensor spacing in centimeters ***
const float SENSOR_DISTANCE_CM = 10.0;

// State machine
bool  waitingForStart  = true;
bool  timing           = false;
unsigned long startTime = 0;
unsigned long shotCount = 0;

void setup() {
  Serial.begin(9600);
  pinMode(SENSOR_PIN_1, INPUT_PULLUP);   // HIGH = beam intact, LOW = broken
  pinMode(SENSOR_PIN_2, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);

  Serial.println("=== Nerf Chronograph Ready ===");
  Serial.print("Sensor spacing: ");
  Serial.print(SENSOR_DISTANCE_CM);
  Serial.println(" cm");
  Serial.println("Waiting for shot...");
  Serial.println("------------------------------");
}

void loop() {
  bool beam1 = digitalRead(SENSOR_PIN_1);  // LOW = broken
  bool beam2 = digitalRead(SENSOR_PIN_2);

  // --- START: beam 1 broken while waiting ---
  if (waitingForStart && beam1 == LOW) {
    startTime      = micros();            // microsecond precision
    timing         = true;
    waitingForStart = false;
    digitalWrite(LED_PIN, HIGH);
    // Small debounce — wait for bullet to fully pass sensor 1
    while (digitalRead(SENSOR_PIN_1) == LOW);
  }

  // --- STOP: beam 2 broken while timing ---
  if (timing && beam2 == LOW) {
    unsigned long endTime    = micros();
    unsigned long elapsed_us = endTime - startTime;
    float elapsed_ms         = elapsed_us / 1000.0;
    float elapsed_s          = elapsed_us / 1000000.0;

    // Speed calculations
    float speed_cms  = SENSOR_DISTANCE_CM / elapsed_s;
    float speed_ms   = speed_cms / 100.0;          // m/s
    float speed_fps  = speed_ms * 3.28084;         // ft/s  (common for Nerf)
    float speed_kmh  = speed_ms * 3.6;

    shotCount++;
    digitalWrite(LED_PIN, LOW);

    // --- Serial output (parseable by Serial Monitor or plotter) ---
    Serial.print("SHOT:");
    Serial.print(shotCount);
    Serial.print(" | Time:");
    Serial.print(elapsed_ms, 3);           // 3 decimal places = sub-ms
    Serial.print("ms | ");
    Serial.print(elapsed_us);
    Serial.print("us | Speed:");
    Serial.print(speed_fps, 1);
    Serial.print("fps | ");
    Serial.print(speed_ms, 2);
    Serial.print("m/s | ");
    Serial.print(speed_kmh, 1);
    Serial.println("km/h");

    // Reset for next shot
    timing          = false;
    waitingForStart = true;
    // Wait for beam 2 to clear before re-arming
    while (digitalRead(SENSOR_PIN_2) == LOW);
    delay(200);   // debounce gap between shots
    Serial.println("Ready...");
  }

  // --- Timeout: if timing but no stop after 500ms, abort ---
  if (timing && (micros() - startTime) > 500000UL) {
    Serial.println("TIMEOUT — missed stop sensor, resetting.");
    timing          = false;
    waitingForStart = true;
    digitalWrite(LED_PIN, LOW);
  }
}
