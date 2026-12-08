# ESP32 FreeRTOS for Beginners: Tasks, Two Cores and Queues

![ESP32](https://img.shields.io/badge/ESP32-Arduino%20core%203.x-0066CC?logo=espressif&logoColor=white)
![Chapter](https://img.shields.io/badge/IoTBhai%20Bootcamp-Chapter%2016-E4572E)
![Experiments](https://img.shields.io/badge/experiments-3-E07B00)
![License](https://img.shields.io/badge/license-MIT-13233A)

Arduino code for **Chapter 16: FreeRTOS & Task Management** of the **IoTBhai Full-Stack IoT Engineer Bootcamp**.

Until now, one `loop()` did every job: read the sensor, draw the screen, blink the LED, one after another. If one job waited, every job waited. This chapter gives **every job its own loop**: a FreeRTOS **task**. You put tasks on the ESP32's **two cores** and pass data between them with a **queue**.

And here's the surprise: you've been using FreeRTOS **since Chapter 6**. `setup()` and `loop()` already run inside a task called `loopTask`.

**One video, three parts, three experiments.** Each experiment adds one new idea. The first two need only the ESP32 board.

| Part | Topic | # | Experiment | Hardware | Code |
|---|---|---|---|---|---|
| 1 | **Tasks** | 1 | Hello, tasks: two jobs, two tasks | ESP32 only | [`Ch16_1_Hello_Tasks`](Part-1-Tasks/Ch16_1_Hello_Tasks) |
| 2 | **Two cores** | 2 | Pin one task to Core 0, one to Core 1 | ESP32 only | [`Ch16_2_Two_Cores`](Part-2-Two-Cores/Ch16_2_Two_Cores) |
| 3 | **Queue + the lab** | 3 | DHT22 on Core 0 → queue → e-Paper on Core 1 | DHT22 + 1.54" e-Paper | [`Ch16_3_Lab_Sensor_Display`](Part-3-Lab-Sensor-Display/Ch16_3_Lab_Sensor_Display) |

---

## The idea in one picture

```
One loop() (Ch 6–15)          Tasks (Ch 16)
┌──────────────────────┐      Core 0                    Core 1
│ read DHT22           │      ┌────────────┐  queue    ┌─────────────┐
│ draw e-Paper         │  →   │ sensorTask │ ───────▶ │ displayTask │
│ blink LED            │      └────────────┘           └─────────────┘
│ ...one at a time     │      each task has its own loop and its own delay()
└──────────────────────┘
```

**Three words for this chapter:**

| Word | Meaning |
|---|---|
| **Task** | A function with its own forever loop. Several tasks run side by side. |
| **Core** | The ESP32 has two CPU cores, 0 and 1. Each one can run a task at the same moment. |
| **Queue** | A waiting line between two tasks. One puts data in, the other takes it out. |

---

## Software (all experiments)

1. **Arduino IDE 2.x** with the **ESP32 board package**, core **3.x** (Boards Manager → *esp32* by Espressif).
2. Board: **ESP32 Dev Module**.
3. Serial Monitor: **115200 baud**.
4. FreeRTOS is built into the ESP32 core: no `#include` and no library needed. Only Experiment 3 needs libraries (listed in its section).

### What you need (whole chapter)

| Part | Used in | Buy |
|---|---|---|
| ESP32 DevKit (classic ESP32-WROOM-32) | All | [AliExpress](https://s.click.aliexpress.com/e/_c2IAMVUX) · [Amazon](https://amzn.to/493Wv5A) |
| On-board LED (GPIO 2) | 1, 2 | on the DevKit |
| DHT22 module | 3 (from Chapter 11) | [amazon.com/shop/iotbhai](https://www.amazon.com/shop/iotbhai) |
| Waveshare 1.54" e-Paper V2 (200×200) | 3 (from Chapters 13 and 15) | [amazon.com/shop/iotbhai](https://www.amazon.com/shop/iotbhai) |
| Breadboard and jumper wires | 3 | [amazon.com/shop/iotbhai](https://www.amazon.com/shop/iotbhai) |

---

## Experiment 1: Hello, Tasks

Two jobs: blink the LED every 250 ms, and print a counter every second. Each job gets **its own task**, with its own `while (true)` loop and its own `delay()`.

In one `loop()`, a `delay()` freezes every job (the Chapter 10 problem). **Inside a task, `delay()` pauses only that task.** The other task keeps running.

#### Wiring

None. The LED on GPIO 2 is on the DevKit board.

#### [`Ch16_1_Hello_Tasks`](Part-1-Tasks/Ch16_1_Hello_Tasks/Ch16_1_Hello_Tasks.ino)

```cpp
void blinkTask(void *parameter) {
  pinMode(LED_PIN, OUTPUT);
  while (true) {                    // a task loops forever
    digitalWrite(LED_PIN, HIGH);
    delay(250);                     // pauses blinkTask only
    digitalWrite(LED_PIN, LOW);
    delay(250);
  }
}

//          function   name     stack  parameter priority handle
xTaskCreate(blinkTask, "blink", 2048,  NULL,     1,       NULL);
xTaskCreate(countTask, "count", 2048,  NULL,     1,       NULL);
```

The six arguments of `xTaskCreate()`:

| Argument | Here | Meaning |
|---|---|---|
| function | `blinkTask` | The task's code |
| name | `"blink"` | A name, for debugging |
| stack | `2048` | Memory for the task, in bytes |
| parameter | `NULL` | Data to hand to the task (none here) |
| priority | `1` | Higher number = more important. `1` is the same as `loop()` |
| handle | `NULL` | A way to control the task later (not needed here) |

Expected Serial Monitor output:

```
setup() runs in task: loopTask
count = 1
count = 2
count = 3
```

The LED blinks the whole time. Neither job waits for the other.

| Problem | Likely cause | Fix |
|---|---|---|
| LED doesn't blink | Your board's LED isn't on GPIO 2 | Change `LED_PIN`, or connect an LED + 220 Ω resistor to GPIO 2 |
| Nothing in the Serial Monitor | Wrong baud rate | Set it to 115200 and press EN (reset) |

---

## Experiment 2: Two Cores

The ESP32 has **two CPU cores**. You can choose where each task runs:

| Core | What runs there |
|---|---|
| **Core 0** | The ESP32's own system work (and Wi-Fi, in Phase 2) |
| **Core 1** | The Arduino core: `setup()` and `loop()` |

The only change from Experiment 1 is `xTaskCreatePinnedToCore()`. It has one extra argument at the end: the core number. Plain `xTaskCreate()` lets a task run on either core.

#### Wiring

None.

#### [`Ch16_2_Two_Cores`](Part-2-Two-Cores/Ch16_2_Two_Cores/Ch16_2_Two_Cores.ino)

```cpp
//                      function   name     stack parameter priority handle core
xTaskCreatePinnedToCore(blinkTask, "blink", 2048, NULL,     1,       NULL,  0);
xTaskCreatePinnedToCore(countTask, "count", 2048, NULL,     1,       NULL,  1);

// inside a task: which core am I running on?
Serial.printf("core %d\n", xPortGetCoreID());
```

Expected Serial Monitor output:

```
loop() runs on core 1
blinkTask runs on core 0
countTask on core 1: count = 1
countTask on core 1: count = 2
```

| Problem | Likely cause | Fix |
|---|---|---|
| Compile error on `xTaskCreatePinnedToCore` | Board is not an ESP32 | Select **ESP32 Dev Module** |
| blinkTask prints a different core | `xTaskCreate()` used instead of the pinned version | Use `xTaskCreatePinnedToCore()` with `0` as the last argument |

---

## Experiment 3: The Lab, Sensor → Queue → Display

Everything together: two tasks on two cores, passing readings through a **queue**.

| Task | Core | Job |
|---|---|---|
| `sensorTask` | 0 | Reads the DHT22 every 2 s and puts the reading in the queue (`xQueueSend`) |
| `displayTask` | 1 | Waits for a reading (`xQueueReceive`) and shows it on the e-Paper |

It's the **same breadboard as Chapter 15**: nothing to rewire.

The queue holds up to 5 readings. It keeps a **copy** of each one, so the two tasks never share a variable. While the queue is empty, `displayTask` just waits and uses no CPU. If the queue is full, new readings are dropped.

#### Wiring

**DHT22** (module with the pull-up on board), same as Chapter 15:

| DHT22 pin | ESP32 pin |
|---|---|
| VCC | GPIO 26 (the sketch sets it HIGH; 3V3 also works) |
| DATA | GPIO 27 |
| GND | GND |

**Waveshare 1.54" e-Paper V2** (SPI), same as Chapters 13 and 15:

| e-Paper pin | ESP32 pin |
|---|---|
| VCC | 3V3 |
| GND | GND |
| DIN | GPIO 23 (MOSI) |
| CLK | GPIO 18 (SCK) |
| CS | GPIO 5 |
| DC | GPIO 17 |
| RST | GPIO 16 |
| BUSY | GPIO 4 |

> **Why GPIO 27 and not GPIO 15 like Chapter 11?** GPIO 15 is a strapping pin. GPIO 27 has no boot side effects (same choice as Chapter 15).

#### Libraries

Install from the Library Manager:

| Library | Author |
|---|---|
| DHT sensor library | Adafruit (also installs *Adafruit Unified Sensor*) |
| GxEPD2 | Jean-Marc Zingg (also installs *Adafruit GFX Library*) |

#### [`Ch16_3_Lab_Sensor_Display`](Part-3-Lab-Sensor-Display/Ch16_3_Lab_Sensor_Display/Ch16_3_Lab_Sensor_Display.ino)

```cpp
struct Reading { float temp; float hum; };        // one message in the queue

readingQueue = xQueueCreate(5, sizeof(Reading));  // room for 5 readings

// sensorTask (Core 0): put a reading in
xQueueSend(readingQueue, &r, 0);                  // 0 = don't wait if full

// displayTask (Core 1): wait for a reading, take it out
xQueueReceive(readingQueue, &r, portMAX_DELAY);   // waits here
```

Expected Serial Monitor output:

```
[core 0] sensor  sent 27.4 C  62 %
[core 1] display got  27.4 C  62 %
[core 0] sensor  sent 27.5 C  62 %
[core 1] display got  27.5 C  62 %
```

The e-Paper shows the temperature and humidity, updated every 2 seconds with a fast partial refresh. An e-Paper refresh is slow, but the sensor doesn't care: it runs in its own task and still reads every 2 s.

| Problem | Likely cause | Fix |
|---|---|---|
| `sensor  read failed` | DATA not on GPIO 27, or no pull-up | Check the wiring. A bare DHT22 sensor needs a 10 kΩ pull-up from DATA to 3V3 |
| e-Paper stays blank | Wrong panel driver or SPI pins | This sketch is for the 200×200 **V2** panel (`GxEPD2_154_D67`). Check CS 5 / DC 17 / RST 16 / BUSY 4 |
| Faint ghost of old numbers | Partial refresh leaves traces over time | Normal for e-Paper. Press EN for a full refresh |
| `display got` never appears | Queue not created before the tasks | Keep `xQueueCreate()` above the two `xTaskCreatePinnedToCore()` lines |

---

## Chapter 16 summary

| # | Experiment | New function | Lesson |
|---|---|---|---|
| 1 | Hello, tasks | `xTaskCreate()` | Two jobs run side by side. `loop()` was a task all along |
| 2 | Two cores | `xTaskCreatePinnedToCore()` · `xPortGetCoreID()` | Pin a task to Core 0 or Core 1 |
| 3 | The lab | `xQueueCreate()` · `xQueueSend()` · `xQueueReceive()` | Pass data between tasks with a queue |

### Three rules to remember

1. **A task never ends.** It loops forever with `while (true)`. If it returns, the ESP32 crashes and restarts.
2. **`delay()` pauses only its own task.** The other tasks keep running.
3. **Pass data with a queue**, not a shared variable.

Memory per task: 2048 bytes is enough for a small task. Give more when it uses a library: the e-Paper task gets 8192. More FreeRTOS tools (priorities, mutexes, semaphores) come later, when a project needs them.

Next: **Chapter 17, Debugging.** A crash, a reboot, a strange value: how do you find out why?

---

## About

Made for the **IoTBhai Full-Stack IoT Engineer Bootcamp**, Phase 1.
Written for an ESP32 DevKit (ESP32-WROOM-32) with ESP32 Arduino core 3.x. Hardware testing in progress.

- 🌐 Website: [iotbhai.io](https://iotbhai.io/)
- ▶️ YouTube: [@IoTBhai](https://www.youtube.com/@IoTBhai) · [Bootcamp playlist](https://www.youtube.com/playlist?list=PL2NeaKs4fcMzFLZ_7MP8Pd75mSjpxnyXi)
- 💻 More chapters: [github.com/ittipu](https://github.com/ittipu)

Some "Buy" links in this README are affiliate links. Buying through them supports the channel at no extra cost to you.
More recommended parts: [amazon.com/shop/iotbhai](https://www.amazon.com/shop/iotbhai)

## License

[MIT](LICENSE). Use it, change it and share it in your own projects.
