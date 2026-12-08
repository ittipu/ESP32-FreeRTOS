/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 16 · Experiment 2 — Two cores   (Part 2 · deck slide 6)

  The ESP32 has TWO CPU cores. You can choose where each task runs:
    blinkTask   on Core 0
    countTask   on Core 1   (the same core that runs setup() and loop())

  The only change from Experiment 1: xTaskCreatePinnedToCore().
  It has one extra argument at the end, the core number: 0 or 1.
  Each task prints xPortGetCoreID(), the core it is running on.

  Core 0 also runs the ESP32's own system work (and Wi-Fi, in Phase 2).
  Core 1 is the Arduino core.

  Wiring: none. The LED on GPIO 2 is on the DevKit board.

  Serial Monitor: 115200 baud. Expected output:
    loop() runs on core 1
    blinkTask runs on core 0
    countTask on core 1: count = 1
    countTask on core 1: count = 2

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const int LED_PIN = 2;

// Task 1: blink the LED (Core 0)
void blinkTask(void *parameter) {
  pinMode(LED_PIN, OUTPUT);
  Serial.printf("blinkTask runs on core %d\n", xPortGetCoreID());
  while (true) {
    digitalWrite(LED_PIN, HIGH);
    delay(250);
    digitalWrite(LED_PIN, LOW);
    delay(250);
  }
}

// Task 2: print a counter (Core 1)
void countTask(void *parameter) {
  int count = 0;
  while (true) {
    count++;
    Serial.printf("countTask on core %d: count = %d\n", xPortGetCoreID(), count);
    delay(1000);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("\nloop() runs on core %d\n", xPortGetCoreID());

  //                      function   name     stack parameter priority handle core
  xTaskCreatePinnedToCore(blinkTask, "blink", 2048, NULL,     1,       NULL,  0);
  xTaskCreatePinnedToCore(countTask, "count", 2048, NULL,     1,       NULL,  1);
}

void loop() {
  delay(1000);
}
