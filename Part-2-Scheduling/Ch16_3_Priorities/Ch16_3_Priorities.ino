/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 16 · Experiment 3 — Priorities and starvation   (Part 2 · deck slide 7)

  Two tasks pinned to Core 0:
    blinkTask   priority 1 · toggles the LED, then vTaskDelay(500)
    workerTask  priority WORKER_PRIORITY · does a little work, then waits

  Press the BOOT button to switch how the worker waits:
    vTaskDelay(10)  → it Blocks. blink runs, IDLE0 runs. All fine.
    busy loop       → it never Blocks. What happens next depends on its priority:
      WORKER_PRIORITY 3 (higher): blink never runs, the LED freezes.
      WORKER_PRIORITY 1 (same):   blink still runs (equal priorities take turns),
                                  the LED keeps blinking.
      Either way IDLE0 (priority 0) never runs. After about 5 s the Task Watchdog
      prints an error naming IDLE0. That's Chapter 19's topic: here we just see it.

  Priorities on the ESP32 go from 0 to 24 (configMAX_PRIORITIES = 25).
  Higher number = more important. IDLE = 0, loopTask = 1.

  loop() runs on Core 1, so it keeps reading the button and printing a status
  line even while Core 0 is starved.

  Try both: run with WORKER_PRIORITY 3, then change it to 1 and upload again.

  Wiring: none (on-board LED GPIO 2, BOOT button GPIO 0).

  Serial Monitor: 115200 baud. Expected output (busy, priority 3):
    worker: vTaskDelay(10) · blink toggles/s: 2
    >>> BOOT pressed: worker now uses a BUSY LOOP
    worker: busy loop      · blink toggles/s: 0
    E (12345) task_wdt: Task watchdog got triggered. The following tasks/users did not reset the watchdog in time:
    E (12345) task_wdt:  - IDLE0 (CPU 0)
    E (12345) task_wdt: Tasks currently running:
    E (12345) task_wdt: CPU 0: worker
    E (12345) task_wdt: CPU 1: loopTask
  The exact task_wdt text depends on the core version: copy yours from the board.

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const int LED_PIN  = 2;
const int BOOT_PIN = 0;
const UBaseType_t WORKER_PRIORITY = 3;   // try 3 (higher than blink), then 1 (same)

volatile bool     workerBusy = false;
volatile uint32_t toggles    = 0;

void blinkTask(void *p) {
  pinMode(LED_PIN, OUTPUT);
  for (;;) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    toggles++;
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

void workerTask(void *p) {
  for (;;) {
    uint32_t t = millis();
    while (millis() - t < 2) { }            // 2 ms of pretend work
    if (workerBusy) {
      t = millis();
      while (millis() - t < 10) { }         // wait by spinning: never Blocks
    } else {
      vTaskDelay(pdMS_TO_TICKS(10));        // wait by Blocking
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(BOOT_PIN, INPUT_PULLUP);
  Serial.printf("\nChapter 16 · Experiment 3 · worker priority %u, blink priority 1, both on Core 0\n", WORKER_PRIORITY);
  Serial.println("Press BOOT to switch the worker between vTaskDelay and a busy loop.");

  xTaskCreatePinnedToCore(blinkTask,  "blink",  2048, NULL, 1,               NULL, 0);
  xTaskCreatePinnedToCore(workerTask, "worker", 2048, NULL, WORKER_PRIORITY, NULL, 0);
}

// loopTask runs on Core 1: it is not affected by what happens on Core 0.
void loop() {
  static uint32_t lastReport = 0;
  static bool lastBtn = HIGH;

  bool btn = digitalRead(BOOT_PIN);
  if (lastBtn == HIGH && btn == LOW) {        // pressed
    workerBusy = !workerBusy;
    Serial.printf(">>> BOOT pressed: worker now uses %s\n", workerBusy ? "a BUSY LOOP" : "vTaskDelay(10)");
    delay(50);                                // crude debounce (fine here: loopTask only)
  }
  lastBtn = btn;

  if (millis() - lastReport >= 1000) {
    lastReport = millis();
    uint32_t n = toggles;
    toggles = 0;
    Serial.printf("worker: %-14s · blink toggles/s: %lu\n", workerBusy ? "busy loop" : "vTaskDelay(10)", n);
  }
  delay(10);
}
