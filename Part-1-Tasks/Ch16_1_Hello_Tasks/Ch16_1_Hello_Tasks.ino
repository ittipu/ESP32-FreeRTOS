/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 16 · Experiment 1 — Hello, tasks   (Part 1 · deck slide 5)

  Two tasks of our own, plus the one you have used since Chapter 6:
    blinkTask   toggles the on-board LED every 500 ms
    countTask   prints a counter every 1 s
    loop()      already runs inside a FreeRTOS task called "loopTask"

  Every task prints its name, its core and its free stack, so you can see
  that loop() is just one more task (priority 1, Core 1, 8 KB stack).

  Things to notice
    - Each task has its own for(;;) loop and its own delay. None waits for the others.
    - On the ESP32, delay() calls vTaskDelay(): it pauses this task only, not the CPU.
    - xTaskCreate() does not pin a task. countTask may print core 0 or core 1.
    - Stack sizes are in BYTES on the ESP32 (the FreeRTOS docs say words).

  Wiring: none. The LED on GPIO 2 is on the DevKit board.

  Serial Monitor: 115200 baud. Expected output (core of countTask may differ):
    setup() runs in task "loopTask" · core 1 · priority 1
    [blink]    core 0 · priority 1 · free stack 1316 bytes
    [count]    count=1 · core 0 · free stack 1308 bytes
    [loopTask] core 1 · free stack 6884 bytes
    [count]    count=2 · core 1 · free stack 1308 bytes

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const int LED_PIN = 2;

// ---------- task 1: blink ----------
void blinkTask(void *pvParameters) {
  pinMode(LED_PIN, OUTPUT);
  Serial.printf("[blink]    core %d · priority %u · free stack %u bytes\n",
                xPortGetCoreID(), uxTaskPriorityGet(NULL), uxTaskGetStackHighWaterMark(NULL));
  for (;;) {                                   // a task never returns
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    vTaskDelay(pdMS_TO_TICKS(500));            // block this task for 500 ms
  }
}

// ---------- task 2: count ----------
void countTask(void *pvParameters) {
  uint32_t count = 0;
  for (;;) {
    count++;
    Serial.printf("[count]    count=%lu · core %d · free stack %u bytes\n",
                  count, xPortGetCoreID(), uxTaskGetStackHighWaterMark(NULL));
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.printf("setup() runs in task \"%s\" · core %d · priority %u\n",
                pcTaskGetName(NULL), xPortGetCoreID(), uxTaskPriorityGet(NULL));

  //          function    name     stack(bytes) parameter priority handle
  xTaskCreate(blinkTask, "blink", 2048,        NULL,     1,       NULL);
  xTaskCreate(countTask, "count", 2048,        NULL,     1,       NULL);
}

// loop() is the body of loopTask. delay() here blocks loopTask only:
// blink and count keep running.
void loop() {
  Serial.printf("[%s] core %d · free stack %u bytes\n",
                pcTaskGetName(NULL), xPortGetCoreID(), uxTaskGetStackHighWaterMark(NULL));
  delay(5000);
}
