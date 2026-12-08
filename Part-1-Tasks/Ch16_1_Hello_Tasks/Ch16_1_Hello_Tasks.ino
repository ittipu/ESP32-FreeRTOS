/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 16 · Experiment 1 — Hello, tasks   (Part 1 · deck slide 5)

  Two jobs, two tasks. Each task is a small loop of its own:
    blinkTask   blinks the on-board LED every 500 ms
    countTask   prints a counter every 1 second

  delay() inside a task pauses ONLY that task. The other task keeps running.
  (In one loop(), a delay() would freeze every job. That was the Ch 10 problem.)

  Bonus: setup() and loop() also run inside a task, called "loopTask".
  You have been using FreeRTOS since Chapter 6.

  Wiring: none. The LED on GPIO 2 is on the DevKit board.

  Serial Monitor: 115200 baud. Expected output:
    setup() runs in task: loopTask
    count = 1
    count = 2
    count = 3
  ...while the LED blinks twice as fast, all by itself.

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const int LED_PIN = 2;

// Task 1: blink the LED
void blinkTask(void *parameter) {
  pinMode(LED_PIN, OUTPUT);
  while (true) {                              // a task loops forever
    digitalWrite(LED_PIN, HIGH);
    delay(250);                               // pauses blinkTask only
    digitalWrite(LED_PIN, LOW);
    delay(250);
  }
}

// Task 2: print a counter
void countTask(void *parameter) {
  int count = 0;
  while (true) {
    count++;
    Serial.printf("count = %d\n", count);
    delay(1000);                              // pauses countTask only
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("\nsetup() runs in task: %s\n", pcTaskGetName(NULL));

  //          function   name     stack  parameter priority handle
  xTaskCreate(blinkTask, "blink", 2048,  NULL,     1,       NULL);
  xTaskCreate(countTask, "count", 2048,  NULL,     1,       NULL);
}

void loop() {
  // Nothing to do here: the two tasks do all the work.
  delay(1000);
}
