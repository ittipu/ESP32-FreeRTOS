/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 16 · Experiment 8 — The ISR rings the bell, a task does the work
  (Part 3 · deck slide 12 · callback: Ch 10 interrupts, IRAM_ATTR, volatile)

  An interrupt service routine (ISR) must be tiny: no Serial, no delay(), no I2C.
  So the BOOT-button ISR does one thing: it gives a binary semaphore.
  buttonTask sits Blocked on that semaphore (0% CPU) and wakes to do the slow work.

    BOOT press → ISR (a few µs) → xSemaphoreGiveFromISR() → buttonTask wakes

  portYIELD_FROM_ISR(): if the give woke a task with a higher priority than the one
  that was interrupted, switch to it as soon as the ISR ends, not at the next tick.

  The bounce problem
    A mechanical button bounces: one press can fire the ISR several times within a
    few milliseconds. This sketch counts both:
      ISR fired   how many times the interrupt ran (raw edges)
      press       presses accepted after a 50 ms debounce, done IN THE TASK
    Set DEBOUNCE_MS to 0 to see every bounce counted as a press.
    Some DevKits have a capacitor on the BOOT button and barely bounce. If you see
    "ISR fired 1" every time, your board filters it in hardware.

  Wiring: none (BOOT button GPIO 0, pulled up on the board, LOW when pressed).

  Serial Monitor: 115200 baud. Expected output:
    buttonTask waiting on btnSem...
    press #1 · ISR fired 3 times so far
      bounce ignored (2 ms after the last press)
      bounce ignored (5 ms after the last press)
    press #2 · ISR fired 4 times so far

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const int BOOT_PIN = 0;
const uint32_t DEBOUNCE_MS = 50;     // set to 0 to count every bounce

SemaphoreHandle_t btnSem;            // binary semaphore: the "bell"
volatile uint32_t isrCount = 0;      // changed in the ISR, so volatile (Ch 10)

void IRAM_ATTR onBoot() {            // IRAM_ATTR: ISR code lives in fast RAM (Ch 10)
  isrCount++;
  BaseType_t woken = pdFALSE;
  xSemaphoreGiveFromISR(btnSem, &woken);
  if (woken) portYIELD_FROM_ISR();
}

void buttonTask(void *p) {
  uint32_t presses = 0, lastPress = 0;
  Serial.println("buttonTask waiting on btnSem...");
  for (;;) {
    xSemaphoreTake(btnSem, portMAX_DELAY);       // Blocked until the ISR gives
    uint32_t now = millis();                     // slow work is fine here
    if (presses > 0 && now - lastPress < DEBOUNCE_MS) {
      Serial.printf("  bounce ignored (%lu ms after the last press)\n", now - lastPress);
      continue;
    }
    presses++;
    lastPress = now;
    Serial.printf("press #%lu · ISR fired %lu times so far\n", presses, isrCount);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\nChapter 16 · Experiment 8 · press the BOOT button");

  btnSem = xSemaphoreCreateBinary();             // starts empty
  xTaskCreatePinnedToCore(buttonTask, "button", 3072, NULL, 2, NULL, 1);

  pinMode(BOOT_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BOOT_PIN), onBoot, FALLING);
}

void loop() {
  vTaskDelete(NULL);                             // all the work happens in buttonTask
}
