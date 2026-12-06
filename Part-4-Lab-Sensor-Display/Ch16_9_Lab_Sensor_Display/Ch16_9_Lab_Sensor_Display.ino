/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 16 · Experiment 9 — The lab: sensor on Core 0 → queue → display on Core 1
  (Part 4 · deck slide 13 · callback: Ch 11 DHT22, Ch 13 I2C OLED)

  Everything from this chapter, working together:
    sensorTask   Core 0 · priority 2 · reads the DHT22 every 2 s (vTaskDelayUntil)
                 and sends a Reading into the queue
    queue        holds up to 5 Readings. It copies them: nothing is shared
    displayTask  Core 1 · priority 1 · Blocks on xQueueReceive(), draws each Reading
                 on the OLED. Only this task touches the I2C bus, so the OLED needs
                 no mutex
    logMutex     both tasks write to Serial, so every log line goes through one mutex
    loopTask     has nothing left to do and deletes itself
  Every 10 readings both tasks report their free stack (callback: Experiment 5).

  Wiring
    DHT22 (module with pull-up on board)
      VCC -> 3V3   DATA -> GPIO 27   GND -> GND
      (GPIO 27, not 15 as in Ch 11: GPIO 15 is a strapping pin. Same as Ch 15.)
    1.3" I2C OLED, SH1106 128x64 (same as the Ch 13 practical)
      VCC -> 3V3   GND -> GND   SDA -> GPIO 21   SCL -> GPIO 22   address 0x3C

  Libraries (Library Manager)
    "DHT sensor library" by Adafruit (+ "Adafruit Unified Sensor")
    "U8g2" by oliver

  Gotcha: the DHT library turns interrupts off for a few ms during each read
  (the sensor's timing is that strict). Harmless here, worth knowing.

  Serial Monitor: 115200 baud. Expected output:
    [core 1] setup: queue, mutex and 2 tasks created
    [core 0] sensor: 27.4 C  62 % -> queue (#1)
    [core 1] display: drew #1
    [core 0] sensor: 27.5 C  62 % -> queue (#2)
    [core 1] display: drew #2
    ...
    [core 0] sensor free stack: 2600 bytes
    [core 1] display free stack: 2900 bytes

  Board: ESP32 Dev Module · Arduino core 3.x
*/

#include <DHT.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <stdarg.h>

const int DHT_PIN = 27;
#define OLED_ADDR 0x3C
#define SDA_PIN   21
#define SCL_PIN   22

DHT dht(DHT_PIN, DHT22);
U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);

struct Reading {                     // one message in the queue
  float    temp;
  float    hum;
  uint32_t n;                        // reading number
};

QueueHandle_t     readingQ;
SemaphoreHandle_t logMutex;

// printf-style logging behind the mutex: one whole line at a time, with the core number
void logLine(const char *fmt, ...) {
  char line[96];
  va_list args;
  va_start(args, fmt);
  vsnprintf(line, sizeof line, fmt, args);
  va_end(args);
  xSemaphoreTake(logMutex, portMAX_DELAY);
  Serial.printf("[core %d] %s\n", xPortGetCoreID(), line);
  xSemaphoreGive(logMutex);
}

// ---------- Core 0 · producer ----------
void sensorTask(void *p) {
  TickType_t lastWake = xTaskGetTickCount();
  uint32_t n = 0;
  for (;;) {
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(2000));    // exactly every 2 s
    Reading r;
    r.temp = dht.readTemperature();
    r.hum  = dht.readHumidity();
    if (isnan(r.temp) || isnan(r.hum)) {
      logLine("sensor: read failed (check DATA on GPIO %d)", DHT_PIN);
      continue;
    }
    r.n = ++n;
    if (xQueueSend(readingQ, &r, 0) == pdTRUE)
      logLine("sensor: %.1f C  %.0f %% -> queue (#%lu)", r.temp, r.hum, r.n);
    else
      logLine("sensor: queue full, dropped #%lu", r.n);
    if (r.n % 10 == 0) logLine("sensor free stack: %u bytes", uxTaskGetStackHighWaterMark(NULL));
  }
}

// ---------- Core 1 · consumer ----------
void drawReading(const Reading &r) {
  char big[16], small[16], num[12];
  snprintf(big,   sizeof big,   "%.1f\xB0" "C", r.temp);   // \xB0 = degree sign in U8g2 _tf fonts
  snprintf(small, sizeof small, "%.0f%% RH", r.hum);
  snprintf(num,   sizeof num,   "#%lu", r.n);
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x10_tf);
  oled.drawStr(0, 9, "ROOM - DHT22");
  oled.setFont(u8g2_font_helvB18_tf);
  oled.drawStr(0, 36, big);
  oled.setFont(u8g2_font_helvR10_tf);
  oled.drawStr(0, 52, small);
  oled.setFont(u8g2_font_6x10_tf);
  oled.drawStr(0, 63, num);
  oled.drawStr(92, 63, "core 1");
  oled.sendBuffer();
}

void displayTask(void *p) {
  Reading r;
  for (;;) {
    xQueueReceive(readingQ, &r, portMAX_DELAY);         // Blocked until a Reading arrives
    drawReading(r);
    logLine("display: drew #%lu", r.n);
    if (r.n % 10 == 0) logLine("display free stack: %u bytes", uxTaskGetStackHighWaterMark(NULL));
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\nChapter 16 · Experiment 9 · the lab");

  dht.begin();
  Wire.begin(SDA_PIN, SCL_PIN);
  oled.setI2CAddress(OLED_ADDR * 2);                    // U8g2 wants the address x 2
  oled.begin();
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x10_tf);
  oled.drawStr(0, 30, "Waiting for DHT22...");
  oled.sendBuffer();

  readingQ = xQueueCreate(5, sizeof(Reading));          // 5 Readings, copied in and out
  logMutex = xSemaphoreCreateMutex();

  //                      function     name       stack prm   prio handle core
  xTaskCreatePinnedToCore(sensorTask,  "sensor",  4096, NULL, 2,   NULL,  0);
  xTaskCreatePinnedToCore(displayTask, "display", 4096, NULL, 1,   NULL,  1);
  logLine("setup: queue, mutex and 2 tasks created");
}

void loop() {
  vTaskDelete(NULL);                                    // the tasks do everything now
}
