/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 16 · Experiment 3 — The lab: sensor → queue → display
  (Part 3 · deck slide 8 · same DHT22 + e-Paper setup as Chapter 15)

  Two tasks on two cores, passing data through a queue:
    sensorTask   Core 0 · reads the DHT22 every 2 s and puts the reading in the queue
    queue        a waiting line that holds up to 5 readings
    displayTask  Core 1 · waits for a reading, then shows it on the e-Paper

  The queue COPIES each reading, so the two tasks never share a variable.
  While the queue is empty, displayTask simply waits and uses no CPU.

  Bonus: an e-Paper refresh is slow (it takes a moment). The sensor doesn't care:
  it runs in its own task, so it still reads every 2 s.

  Wiring (exactly the Chapter 15 breadboard, nothing to change)
    DHT22 module:  VCC -> GPIO 26 (we just set it HIGH)   DATA -> GPIO 27   GND -> GND
                   (VCC on 3V3 also works)
    Waveshare 1.54" e-Paper V2 (SPI):
                   VCC -> 3V3   GND -> GND
                   DIN -> GPIO 23   CLK -> GPIO 18
                   CS  -> GPIO 5    DC  -> GPIO 17   RST -> GPIO 16   BUSY -> GPIO 4

  Libraries (Library Manager)
    "DHT sensor library" by Adafruit (+ "Adafruit Unified Sensor")
    "GxEPD2" by Jean-Marc Zingg (+ "Adafruit GFX Library")

  Serial Monitor: 115200 baud. Expected output:
    [core 0] sensor  sent 27.4 C  62 %
    [core 1] display got  27.4 C  62 %
    [core 0] sensor  sent 27.5 C  62 %
    [core 1] display got  27.5 C  62 %

  Board: ESP32 Dev Module · Arduino core 3.x
*/

#include <DHT.h>
#include <GxEPD2_BW.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>

const int DHT_PWR  = 26;
const int DHT_DATA = 27;
DHT dht(DHT_DATA, DHT22);

// e-Paper pins: CS=5, DC=17, RST=16, BUSY=4 (same as Ch 13 and Ch 15)
GxEPD2_BW<GxEPD2_154_D67, GxEPD2_154_D67::HEIGHT> display(GxEPD2_154_D67(5, 17, 16, 4));

// One reading = one message in the queue
struct Reading {
  float temp;
  float hum;
};

QueueHandle_t readingQueue;

// ---------- Core 0: read the sensor ----------
void sensorTask(void *parameter) {
  while (true) {
    Reading r;
    r.temp = dht.readTemperature();
    r.hum  = dht.readHumidity();

    if (isnan(r.temp) || isnan(r.hum)) {
      Serial.printf("[core %d] sensor  read failed, check DATA on GPIO %d\n", xPortGetCoreID(), DHT_DATA);
    } else {
      xQueueSend(readingQueue, &r, 0);          // put it in the queue (don't wait if full)
      Serial.printf("[core %d] sensor  sent %.1f C  %.0f %%\n", xPortGetCoreID(), r.temp, r.hum);
    }
    delay(2000);                                // read every 2 seconds
  }
}

// ---------- Core 1: show it on the e-Paper ----------
void drawReading(const Reading &r) {
  display.setPartialWindow(0, 0, display.width(), display.height());   // fast refresh, no flashing
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);

    display.setFont(&FreeSansBold9pt7b);
    display.setCursor(8, 22);
    display.print("ROOM - DHT22");
    display.drawLine(8, 30, 192, 30, GxEPD_BLACK);

    display.setFont(&FreeSansBold24pt7b);
    display.setCursor(8, 88);
    display.print(r.temp, 1);
    int x = display.getCursorX();
    display.drawCircle(x + 7, 58, 5, GxEPD_BLACK);   // degree sign (GFX fonts have no °)
    display.drawCircle(x + 7, 58, 4, GxEPD_BLACK);
    display.setCursor(x + 15, 88);
    display.print("C");

    display.setFont(&FreeSansBold18pt7b);
    display.setCursor(8, 136);
    display.print(r.hum, 0);
    display.print("% RH");

    display.setFont(&FreeSansBold9pt7b);
    display.setCursor(8, 190);
    display.print("Core 0 -> queue -> Core 1");
  } while (display.nextPage());
}

void displayTask(void *parameter) {
  while (true) {
    Reading r;
    xQueueReceive(readingQueue, &r, portMAX_DELAY);   // wait here until a reading arrives
    Serial.printf("[core %d] display got  %.1f C  %.0f %%\n", xPortGetCoreID(), r.temp, r.hum);
    drawReading(r);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\nChapter 16 · the lab");

  pinMode(DHT_PWR, OUTPUT);
  digitalWrite(DHT_PWR, HIGH);                  // DHT22 on (same wiring as Ch 15)
  dht.begin();

  display.init(115200, true, 2, false);         // same init as Ch 15
  display.setRotation(1);
  display.setFullWindow();                      // one full refresh to clear the screen
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    display.setFont(&FreeSansBold9pt7b);
    display.setCursor(8, 100);
    display.print("Waiting for DHT22...");
  } while (display.nextPage());

  delay(1000);                                  // DHT22 needs ~1 s after power-up

  readingQueue = xQueueCreate(5, sizeof(Reading));   // room for 5 readings

  //                      function     name       stack parameter priority handle core
  xTaskCreatePinnedToCore(sensorTask,  "sensor",  4096, NULL,     1,       NULL,  0);
  xTaskCreatePinnedToCore(displayTask, "display", 8192, NULL,     1,       NULL,  1);   // e-Paper library: more memory
}

void loop() {
  delay(1000);                                  // the two tasks do all the work
}
