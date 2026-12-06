/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 16 · Experiment 6 — A queue between two tasks   (Part 3 · deck slide 10)

  sensorTask (producer, Core 0) makes a "temperature" every 900 ms and sends it.
  displayTask (consumer, Core 1) receives it and pretends to draw it.
  Between them: a queue of 5 floats.

  Press BOOT to change the consumer's speed: FAST → SLOW → STOPPED → FAST ...
    FAST     it takes each value at once. The queue stays nearly empty, and the
             consumer spends most of its time Blocked in xQueueReceive().
    SLOW     2.6 s per value. The queue fills up: "queue full, dropped".
    STOPPED  it takes nothing. 5 values wait, everything else is dropped.

  Why a queue? xQueueSend() COPIES the value into the queue. No variable is shared
  between the tasks, so there is nothing to race on (compare Experiment 7).
  Full queue: the sender can wait (timeout) or give up (timeout 0, as here).
  Empty queue: the receiver Blocks, using no CPU, until data arrives.

  The temperature is simulated so this runs on the bare board. The lab
  (Experiment 9) sends real DHT22 readings the same way.

  Wiring: none (BOOT button GPIO 0).

  Serial Monitor: 115200 baud. Expected output (SLOW):
    [sensor]  sent 27.1 C · in queue: 4
    [display] got 26.9 C
    [sensor]  sent 27.2 C · in queue: 5
    [sensor]  queue full, dropped 27.3 C

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const int BOOT_PIN = 0;
const uint32_t CONSUMER_MS[] = {0, 2600, 0};          // drawing time per value
const char *SPEED_NAME[] = {"FAST", "SLOW", "STOPPED"};

QueueHandle_t q;                     // holds up to 5 floats
volatile int speed = 0;              // 0 fast · 1 slow · 2 stopped

void sensorTask(void *p) {
  float temp = 26.8;
  for (;;) {
    temp += random(-4, 5) / 10.0;                       // a slowly wandering value (±0.4)
    if (xQueueSend(q, &temp, 0) == pdTRUE)              // 0 = don't wait if full
      Serial.printf("[sensor]  sent %.1f C · in queue: %u\n", temp, uxQueueMessagesWaiting(q));
    else
      Serial.printf("[sensor]  queue full, dropped %.1f C\n", temp);
    vTaskDelay(pdMS_TO_TICKS(900));
  }
}

void displayTask(void *p) {
  float t;
  for (;;) {
    if (speed == 2) {                                   // STOPPED: busy elsewhere
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }
    if (uxQueueMessagesWaiting(q) == 0)
      Serial.println("[display] queue empty: Blocked, waiting for data");
    xQueueReceive(q, &t, portMAX_DELAY);                // Blocks until a value arrives
    Serial.printf("[display] got %.1f C\n", t);
    if (CONSUMER_MS[speed]) vTaskDelay(pdMS_TO_TICKS(CONSUMER_MS[speed]));   // "drawing"
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(BOOT_PIN, INPUT_PULLUP);
  Serial.println("\nChapter 16 · Experiment 6 · queue of 5 · press BOOT to change consumer speed");

  q = xQueueCreate(5, sizeof(float));                   // 5 slots, each one float

  xTaskCreatePinnedToCore(sensorTask,  "sensor",  3072, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(displayTask, "display", 3072, NULL, 1, NULL, 1);
}

// loopTask only watches the button.
void loop() {
  static bool lastBtn = HIGH;
  bool btn = digitalRead(BOOT_PIN);
  if (lastBtn == HIGH && btn == LOW) {
    speed = (speed + 1) % 3;
    Serial.printf(">>> consumer speed: %s\n", SPEED_NAME[speed]);
    delay(50);                                          // crude debounce
  }
  lastBtn = btn;
  delay(10);
}
