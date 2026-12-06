/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 16 · Experiment 5 — How big a stack? Measure it.   (Part 2 · deck slide 9)

  Every task gets its own stack. Local variables, function calls and printf all
  live there. Too small and the task writes past its end: a stack overflow.

  bigTask keeps a 1 KB buffer on its stack and prints. Every second it reports
  its HIGH-WATER MARK: the smallest amount of free stack ever seen. That's the
  number to size your stack with.

  Run it three times, changing STACK_BYTES:
    4096  → comfortable. Note the free bytes: peak use = 4096 - free.
    2048  → tight (or overflowing, depending on how much printf needs).
    1536  → overflow. The ESP32 catches it, prints the task name and reboots.
  Rule of thumb: start big, measure, then set peak use + a safety margin.

  ESP32 detail: the stack size passed to xTaskCreate() and the value returned by
  uxTaskGetStackHighWaterMark() are both in BYTES. Vanilla FreeRTOS uses words.

  Honest detail: overflow is checked with a "canary" at each task switch. A very
  large overflow can crash with a different error before the check runs. If you
  see something else (e.g. a LoadProhibited panic), that is still an overflow.

  Wiring: none.

  Serial Monitor: 115200 baud. Expected output with 4096 (numbers will differ):
    bigTask stack: 4096 bytes
    t=1003
    free: 2276 bytes  (peak use 1820 bytes)
  With 1536:
    ***ERROR*** A stack overflow in task big has been detected.
    Backtrace: 0x40083a8d:0x3ffb5f10 0x4008b2c1:0x3ffb5f30 ...   (decoding it: Chapter 17)
    Rebooting...

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const uint32_t STACK_BYTES = 4096;     // try 4096, then 2048, then 1536

void bigTask(void *p) {
  for (;;) {
    char buf[1024];                    // lives on this task's stack
    snprintf(buf, sizeof buf, "t=%lu", millis());
    Serial.println(buf);
    UBaseType_t freeBytes = uxTaskGetStackHighWaterMark(NULL);
    Serial.printf("free: %u bytes  (peak use %lu bytes)\n", freeBytes, STACK_BYTES - freeBytes);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("\nChapter 16 · Experiment 5 · bigTask stack: %lu bytes\n", STACK_BYTES);
  xTaskCreate(bigTask, "big", STACK_BYTES, NULL, 1, NULL);   // stack size in bytes
}

void loop() {
  vTaskDelete(NULL);                   // keep the output to bigTask only
}
