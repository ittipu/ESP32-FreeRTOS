/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 16 · Experiment 4 — Core pinning: one core vs two   (Part 2 · deck slide 8)

  Two "heavy" tasks each do the same fixed amount of maths (about 1 s at full speed).
  We run them twice and time them:
    Run A: both pinned to Core 1        → they take turns: both finish after ~2x
    Run B: heavyA on Core 0, heavyB on Core 1 → real parallel work: ~1x
  The pin is the last argument of xTaskCreatePinnedToCore(): 0 or 1.
  xTaskCreate() (no pin) lets the task run on either core.

  Core 0 is the "system" core. In Phase 2 the Wi-Fi stack runs there too, so
  keep heavy work on Core 1 once Wi-Fi is on. Today there is no Wi-Fi.

  Why setup() waits and loop() deletes itself
    loopTask is also priority 1 on Core 1. If loop() kept spinning, it would take
    turns with the heavy tasks and Run A would look like ~3x instead of ~2x.
    setup() Blocks on a semaphore while the tasks run (Blocked = no CPU), and
    loop() deletes loopTask at the end.

  Wiring: none. Press EN (reset) to run the test again.

  Serial Monitor: 115200 baud. Expected output (your times will differ):
    --- Run A: both on Core 1 ---
    heavyA on core 1: 2010 ms
    heavyB on core 1: 2012 ms
    Run A total: 2013 ms
    --- Run B: split across cores ---
    heavyA on core 0: 1006 ms
    heavyB on core 1: 1005 ms
    Run B total: 1007 ms
    Split is 2.0x faster.

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const uint32_t WORK = 12000000;        // loop count; tune so one task alone takes ~1 s

SemaphoreHandle_t doneSem;             // each heavy task gives it once when finished

void heavy(void *p) {
  uint32_t t0 = millis();
  volatile uint32_t x = 1;             // volatile: the compiler must really do the work
  for (uint32_t i = 0; i < WORK; i++) x = x * 1103515245u + 12345u;
  uint32_t dt = millis() - t0;
  Serial.printf("%s on core %d: %lu ms\n", pcTaskGetName(NULL), xPortGetCoreID(), dt);
  xSemaphoreGive(doneSem);
  vTaskDelete(NULL);                   // a task must never return: delete it instead
}

uint32_t runTest(const char *run, const char *title, BaseType_t coreA, BaseType_t coreB) {
  Serial.printf("--- %s: %s ---\n", run, title);
  uint32_t t0 = millis();
  xTaskCreatePinnedToCore(heavy, "heavyA", 4096, NULL, 1, NULL, coreA);
  xTaskCreatePinnedToCore(heavy, "heavyB", 4096, NULL, 1, NULL, coreB);
  xSemaphoreTake(doneSem, portMAX_DELAY);   // wait for both, using no CPU
  xSemaphoreTake(doneSem, portMAX_DELAY);
  uint32_t total = millis() - t0;
  Serial.printf("%s total: %lu ms\n", run, total);
  return total;
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\nChapter 16 · Experiment 4 · core pinning");
  doneSem = xSemaphoreCreateCounting(2, 0);

  uint32_t a = runTest("Run A", "both on Core 1", 1, 1);
  delay(500);
  uint32_t b = runTest("Run B", "split across cores", 0, 1);
  Serial.printf("Split is %.1fx faster. Press EN to run again.\n", (float)a / b);
}

void loop() {
  vTaskDelete(NULL);                   // nothing left to do: remove loopTask
}
