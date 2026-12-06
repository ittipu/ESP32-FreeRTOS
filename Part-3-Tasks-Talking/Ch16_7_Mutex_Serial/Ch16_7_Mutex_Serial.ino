/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 16 · Experiment 7 — Two tasks, one Serial port, one counter   (Part 3 · deck slide 11)

  Task A runs on Core 0, task B on Core 1, at the same time. Each one:
    1. prints 6 lines, each built from 3 separate Serial.print() calls
    2. adds 1 to a shared counter, 100,000 times
  The whole test runs twice: first WITHOUT a mutex, then WITH one.

  Without the mutex
    - The counter comes up short of 200,000. count++ is three steps
      (read, add, write back). Both cores read the same value, both write +1,
      and one increment is lost. This is a race condition.
    - Lines can mix: "[A] count=[B] count=12". Honest detail: in core 3.x each
      single Serial.print() is already locked, so a line only breaks between
      the 3 calls. Run it a few times: the counter fails every time, the lines
      only sometimes.
  With the mutex
    - xSemaphoreTake() lets one task in, the other waits (Blocked). The counter
      is exact and every line is whole.

  A mutex is not a binary semaphore: it has an OWNER (only the task that took it
  may give it back) and PRIORITY INHERITANCE. Use a mutex to guard Serial, I2C or
  SPI. Use a semaphore to signal (Experiment 8).

  Wiring: none. Press EN (reset) to run the test again.

  Serial Monitor: 115200 baud. Expected output (no mutex part varies):
    ===== WITHOUT mutex =====
    [A] line 0[B] line 0
    [A] line 1
    ...
    count = 131208  (expected 200000)  LOST 68792
    ===== WITH mutex =====
    [A] line 0
    [B] line 0
    ...
    count = 200000  (expected 200000)  OK

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const uint32_t ADDS = 100000;

volatile uint32_t count = 0;         // shared by both tasks
SemaphoreHandle_t lock;              // the mutex
SemaphoreHandle_t doneSem;           // tells setup() a task has finished
volatile bool useMutex = false;
volatile bool go = false;            // start gate

void take() { if (useMutex) xSemaphoreTake(lock, portMAX_DELAY); }
void give() { if (useMutex) xSemaphoreGive(lock); }

void printTask(void *p) {
  const char *me = (const char *)p;  // "A" or "B", passed as the task parameter
  while (!go) { }                    // start gate: both tasks start at the same moment

  // 1 · print lines from 3 separate calls
  for (int i = 0; i < 6; i++) {
    take();
    Serial.print("[");  Serial.print(me);  Serial.print("] line ");
    Serial.print(i);
    Serial.println();
    give();
  }

  // 2 · hammer the shared counter
  for (uint32_t i = 0; i < ADDS; i++) {
    take();
    count++;                         // read, add, write back: not atomic
    give();
  }

  xSemaphoreGive(doneSem);
  vTaskDelete(NULL);
}

void runTest(bool withMutex) {
  useMutex = withMutex;
  count = 0;
  Serial.printf("\n===== %s mutex =====\n", withMutex ? "WITH" : "WITHOUT");
  Serial.flush();
  go = false;
  xTaskCreatePinnedToCore(printTask, "A", 3072, (void *)"A", 1, NULL, 0);
  xTaskCreatePinnedToCore(printTask, "B", 3072, (void *)"B", 1, NULL, 1);
  delay(10);                         // let both reach the gate (B waits on Core 1 while we sleep)
  go = true;
  xSemaphoreTake(doneSem, portMAX_DELAY);
  xSemaphoreTake(doneSem, portMAX_DELAY);
  uint32_t got = count;
  if (got == 2 * ADDS) Serial.printf("count = %lu  (expected %lu)  OK\n", got, 2 * ADDS);
  else                 Serial.printf("count = %lu  (expected %lu)  LOST %lu\n", got, 2 * ADDS, 2 * ADDS - got);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\nChapter 16 · Experiment 7 · mutex");
  lock    = xSemaphoreCreateMutex();
  doneSem = xSemaphoreCreateCounting(2, 0);

  runTest(false);
  delay(1000);
  runTest(true);
  Serial.println("\nPress EN to run again.");
}

void loop() {
  vTaskDelete(NULL);
}
