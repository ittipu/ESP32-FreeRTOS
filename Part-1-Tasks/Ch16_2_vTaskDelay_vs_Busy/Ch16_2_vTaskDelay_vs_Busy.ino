/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 16 · Experiment 2 — Block the task, not the CPU   (Part 1 · deck slide 6)

  Two lessons in one sketch.

  A) vTaskDelay() vs a busy loop   (Core 1)
     blinkTask  priority 1 · toggles the LED every 250 ms
     workerTask priority 2 · does 5 ms of "work", then waits 100 ms
     The worker switches its way of waiting every 8 seconds:
       BLOCKING  vTaskDelay(100)                → it Blocks, blink runs, LED blinks
       BUSY      while (millis() - t < 100) {}  → it never Blocks, it is always the
                                                  highest Ready task on Core 1:
                                                  blink is starved, the LED freezes
     Both tasks are pinned to Core 1, so the other core can't rescue blink.

  B) vTaskDelay() vs vTaskDelayUntil()   (Core 0)
     Two tasks do a random 0–20 ms of work, then wait "100 ms":
       driftTask  vTaskDelay(100)            → period = work + 100 → 100–120 ms
       exactTask  vTaskDelayUntil(&last,100) → period = exactly 100 ms
     Use vTaskDelayUntil() when something must happen at a fixed rate.

  A reporter task on Core 0 prints a summary every second, so the output keeps
  coming even while Core 1 is starved.

  Wiring: none (on-board LED on GPIO 2).

  Serial Monitor: 115200 baud. Expected output:
    worker: BLOCKING · LED toggles/s: 4 · vTaskDelay period: 112 ms · vTaskDelayUntil period: 100 ms
    ...
    --- worker now BUSY: watch the LED stop ---
    worker: BUSY     · LED toggles/s: 0 · vTaskDelay period: 105 ms · vTaskDelayUntil period: 100 ms

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const int LED_PIN = 2;
const uint32_t SWITCH_MS = 8000;      // worker changes mode this often

volatile bool     workerBusy   = false;
volatile uint32_t ledToggles   = 0;
volatile uint32_t driftPeriod  = 0;   // last measured periods, in ms
volatile uint32_t exactPeriod  = 0;

// ---------- A · Core 1 ----------
void blinkTask(void *p) {
  pinMode(LED_PIN, OUTPUT);
  for (;;) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    ledToggles++;
    vTaskDelay(pdMS_TO_TICKS(250));
  }
}

void workerTask(void *p) {
  uint32_t modeStart = millis();
  for (;;) {
    // 5 ms of pretend work
    uint32_t t = millis();
    while (millis() - t < 5) { }

    // wait 100 ms, the right way or the wrong way
    if (workerBusy) {
      t = millis();
      while (millis() - t < 100) { }        // spins: never Blocks
    } else {
      vTaskDelay(pdMS_TO_TICKS(100));       // Blocks: the CPU is free for others
    }

    if (millis() - modeStart >= SWITCH_MS) {
      modeStart = millis();
      workerBusy = !workerBusy;
      // Serial from Core 0 (reporter) keeps working; we just set a flag here.
    }
  }
}

// ---------- B · Core 0 ----------
void driftTask(void *p) {
  uint32_t last = millis();
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(random(0, 21)));   // random work, 0–20 ms
    vTaskDelay(pdMS_TO_TICKS(100));             // "wait 100 ms" AFTER the work
    uint32_t now = millis();
    driftPeriod = now - last;
    last = now;
  }
}

void exactTask(void *p) {
  TickType_t lastWake = xTaskGetTickCount();
  uint32_t last = millis();
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(random(0, 21)));   // same random work
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(100));  // wake 100 ms after the LAST wake
    uint32_t now = millis();
    exactPeriod = now - last;
    last = now;
  }
}

void reporterTask(void *p) {
  bool shownBusy = false;
  for (;;) {
    if (workerBusy != shownBusy) {
      shownBusy = workerBusy;
      Serial.println(shownBusy ? "--- worker now BUSY: watch the LED stop ---"
                               : "--- worker now BLOCKING: the LED is back ---");
    }
    uint32_t toggles = ledToggles;
    ledToggles = 0;
    Serial.printf("worker: %-8s · LED toggles/s: %lu · vTaskDelay period: %lu ms · vTaskDelayUntil period: %lu ms\n",
                  shownBusy ? "BUSY" : "BLOCKING", toggles, driftPeriod, exactPeriod);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\nChapter 16 · Experiment 2");

  //                      function      name       stack prm  prio handle core
  xTaskCreatePinnedToCore(blinkTask,    "blink",    2048, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(workerTask,   "worker",   2048, NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(driftTask,    "drift",    2048, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(exactTask,    "exact",    2048, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(reporterTask, "reporter", 4096, NULL, 1, NULL, 0);
}

// loopTask (Core 1, priority 1) has nothing to do. Delete it so it doesn't
// compete with blink on Core 1.
void loop() {
  vTaskDelete(NULL);
}
