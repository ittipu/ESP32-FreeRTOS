# ESP32 FreeRTOS: Tasks, Priorities, Two Cores, Queues and Mutexes

![ESP32](https://img.shields.io/badge/ESP32-Arduino%20core%203.x-0066CC?logo=espressif&logoColor=white)
![Chapter](https://img.shields.io/badge/IoTBhai%20Bootcamp-Chapter%2016-E4572E)
![Experiments](https://img.shields.io/badge/experiments-9-E07B00)
![License](https://img.shields.io/badge/license-MIT-13233A)

Arduino code for **Chapter 16: FreeRTOS & Task Management** of the **IoTBhai Full-Stack IoT Engineer Bootcamp**.

Until now, one `loop()` did every job: read the sensor, draw the screen, blink the LED, one after another. Chapter 10 kept it responsive with `millis()` state machines. This chapter gives **every job its own loop**: a FreeRTOS **task**. The scheduler shares the CPU, the ESP32's **two cores** run tasks in parallel, and **queues**, **mutexes** and **semaphores** let the tasks work together safely.

And here's the surprise: you've been using FreeRTOS **since Chapter 6**. `setup()` and `loop()` already run inside a task called `loopTask`.

**One video, four parts, nine experiments.** Every idea on the slides has its own small sketch you upload and run right after it. Each one is standalone: one folder, one sketch. **Eight of the nine need only the ESP32 board.**

| Part | Topic | # | Experiment | Hardware | Code |
|---|---|---|---|---|---|
| 1 | **Tasks** | 1 | Hello, tasks: `loop()` is a task too | ESP32 only | [`Ch16_1_Hello_Tasks`](Part-1-Tasks/Ch16_1_Hello_Tasks) |
| | | 2 | `vTaskDelay()` vs a busy loop, and `vTaskDelayUntil()` | ESP32 only | [`Ch16_2_vTaskDelay_vs_Busy`](Part-1-Tasks/Ch16_2_vTaskDelay_vs_Busy) |
| 2 | **Scheduling** | 3 | Priorities and starvation (and the task watchdog) | ESP32 only | [`Ch16_3_Priorities`](Part-2-Scheduling/Ch16_3_Priorities) |
| | | 4 | Core pinning: one core vs two | ESP32 only | [`Ch16_4_Core_Pinning`](Part-2-Scheduling/Ch16_4_Core_Pinning) |
| | | 5 | Stack size: high-water mark and overflow | ESP32 only | [`Ch16_5_Stack_Size`](Part-2-Scheduling/Ch16_5_Stack_Size) |
| 3 | **Tasks talking** | 6 | A queue between two tasks | ESP32 only | [`Ch16_6_Queue`](Part-3-Tasks-Talking/Ch16_6_Queue) |
| | | 7 | A mutex for Serial and a shared counter | ESP32 only | [`Ch16_7_Mutex_Serial`](Part-3-Tasks-Talking/Ch16_7_Mutex_Serial) |
| | | 8 | ISR → binary semaphore → task | ESP32 (BOOT button) | [`Ch16_8_ISR_Semaphore`](Part-3-Tasks-Talking/Ch16_8_ISR_Semaphore) |
| 4 | **The lab** | 9 | DHT22 on Core 0 → queue → OLED on Core 1 | DHT22 + 1.3" I2C OLED | [`Ch16_9_Lab_Sensor_Display`](Part-4-Lab-Sensor-Display/Ch16_9_Lab_Sensor_Display) |

---

## The idea in one picture

```
One loop() (Ch 6–15)          Tasks (Ch 16)
┌──────────────────────┐      Core 0                    Core 1
│ read DHT22           │      ┌────────────┐  queue    ┌─────────────┐
│ draw OLED            │  →   │ sensorTask │ ───────▶ │ displayTask │
│ blink LED            │      └────────────┘           └─────────────┘
│ ...one at a time     │      each with its own loop, its own delay, its own stack
└──────────────────────┘
```

**The scheduler's one rule:** the **highest-priority task that is Ready** runs. A task that waits in `vTaskDelay()` or `xQueueReceive()` is **Blocked** and costs no CPU at all.

| State | Meaning |
|---|---|
| **Running** | Using the CPU right now (one task per core) |
| **Ready** | Wants the CPU, waiting for its turn |
| **Blocked** | Waiting for time, data or a signal: uses no CPU |

### FreeRTOS on the ESP32: four facts the generic tutorials get wrong

| Fact | Detail |
|---|---|
| **`loop()` is already a task** | `loopTask`: priority 1, Core 1, 8 KB stack (core 3.x) |
| **Stack sizes are in bytes** | Vanilla FreeRTOS uses words. On the ESP32, `xTaskCreate(…, 2048, …)` means 2048 **bytes**, and `uxTaskGetStackHighWaterMark()` returns bytes |
| **Priorities are 0 to 24** | `configMAX_PRIORITIES` is 25. Higher number = more important. IDLE = 0 |
| **`delay()` calls `vTaskDelay()`** | It blocks **the calling task only**, not the CPU. The Chapter 10 "no `delay()`" rule still holds when many jobs share one loop; inside a task, blocking is the right thing to do |

---

## Software (all experiments)

1. **Arduino IDE 2.x** with the **ESP32 board package**, core **3.x** (Boards Manager → *esp32* by Espressif).
2. Board: **ESP32 Dev Module**.
3. Serial Monitor: **115200 baud**.
4. Libraries: only Experiment 9 needs any (listed in its section). FreeRTOS is built into the ESP32 core: no `#include` needed.

### What you need (whole chapter)

| Part | Used in | Buy |
|---|---|---|
| ESP32 DevKit (classic ESP32-WROOM-32) | All | [AliExpress](https://s.click.aliexpress.com/e/_c2IAMVUX) · [Amazon](https://amzn.to/493Wv5A) |
| On-board LED (GPIO 2) and BOOT button (GPIO 0) | 1–3, 6, 8 | on the DevKit |
| DHT22 module | 9 (from Chapter 11) | [amazon.com/shop/iotbhai](https://www.amazon.com/shop/iotbhai) |
| 1.3" I2C OLED, SH1106 128×64 | 9 (from Chapter 13) | [amazon.com/shop/iotbhai](https://www.amazon.com/shop/iotbhai) |
| Jumper wires | 9 | [amazon.com/shop/iotbhai](https://www.amazon.com/shop/iotbhai) |

> **No on-board LED** (e.g. DevKitC)? Add an LED + 220 Ω resistor from GPIO 2 to GND.

---

# Part 1: Tasks

## Experiment 1: Hello, Tasks

Two tasks of our own run beside `loop()`: one blinks the LED, one counts. Every task prints its name, its core and its free stack, which shows `loop()` is just one more task.

**Hardware:** just the ESP32. No wiring.

#### [`Ch16_1_Hello_Tasks`](Part-1-Tasks/Ch16_1_Hello_Tasks/Ch16_1_Hello_Tasks.ino): two tasks plus loopTask

```cpp
void blinkTask(void *pvParameters) {
  for (;;) {                                   // a task never returns
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    vTaskDelay(pdMS_TO_TICKS(500));            // block this task for 500 ms
  }
}

//          function    name     stack(bytes) parameter priority handle
xTaskCreate(blinkTask, "blink", 2048,        NULL,     1,       NULL);
```

Expected Serial Monitor output (the core of the unpinned tasks may differ):

```
setup() runs in task "loopTask" · core 1 · priority 1
[blink]    core 0 · priority 1 · free stack 1316 bytes
[count]    count=1 · core 0 · free stack 1308 bytes
[loopTask] core 1 · free stack 6884 bytes
[count]    count=2 · core 1 · free stack 1308 bytes
```

| Problem | Likely cause | Fix |
|---|---|---|
| LED doesn't blink | No LED on GPIO 2 on your board | Add an external LED + 220 Ω on GPIO 2 |
| `count` changes core between lines | `xTaskCreate()` doesn't pin a task | Expected. Experiment 4 shows how to pin |
| Board resets with "stack overflow" | Stack too small for what the task does | Use 2048 bytes or more (Experiment 5) |

## Experiment 2: Block the Task, Not the CPU

**A) `vTaskDelay()` vs a busy loop.** A priority-2 worker and a priority-1 blink task share Core 1. Every 8 s the worker switches how it waits. With `vTaskDelay()` it **Blocks**, so blink gets the CPU. With `while (millis() - t < 100) {}` it **never Blocks**: it's always the highest Ready task, so blink starves and the LED freezes.

**B) `vTaskDelay()` vs `vTaskDelayUntil()`.** Two tasks on Core 0 do a random 0–20 ms of work, then wait "100 ms". `vTaskDelay(100)` waits 100 ms *after* the work, so the period drifts (100–120 ms). `vTaskDelayUntil(&last, 100)` wakes 100 ms after the *last wake*: exactly 100 ms.

**Hardware:** just the ESP32. No wiring.

#### [`Ch16_2_vTaskDelay_vs_Busy`](Part-1-Tasks/Ch16_2_vTaskDelay_vs_Busy/Ch16_2_vTaskDelay_vs_Busy.ino)

```cpp
if (workerBusy) {
  t = millis();
  while (millis() - t < 100) { }        // spins: never Blocks
} else {
  vTaskDelay(pdMS_TO_TICKS(100));       // Blocks: the CPU is free for others
}

vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(100));   // fixed rate, no drift
```

Expected Serial Monitor output (a reporter task on Core 0 keeps printing while Core 1 starves):

```
worker: BLOCKING · LED toggles/s: 4 · vTaskDelay period: 112 ms · vTaskDelayUntil period: 100 ms
--- worker now BUSY: watch the LED stop ---
worker: BUSY     · LED toggles/s: 0 · vTaskDelay period: 105 ms · vTaskDelayUntil period: 100 ms
--- worker now BLOCKING: the LED is back ---
```

| Problem | Likely cause | Fix |
|---|---|---|
| LED never stops | Worker and blink on different cores | Keep both pinned to Core 1, worker at priority 2 |
| Output stops during BUSY | Reporter moved to Core 1 | Keep the reporter on Core 0 |

### Key ideas (Part 1)

- **A task is a function that never returns:** `for (;;) { … }`, or it deletes itself with `vTaskDelete(NULL)`.
- **`loop()` runs in `loopTask`** (priority 1, Core 1). Every sketch since Chapter 6 was a FreeRTOS program.
- **Block the task, not the CPU.** `vTaskDelay()` (and `delay()`) Blocks only the calling task.
- **A busy loop never Blocks** and starves every lower-priority task on its core.
- **`vTaskDelayUntil()`** for a fixed rate; `vTaskDelay()` drifts by the work time.

---

# Part 2: Scheduling

## Experiment 3: Priorities and Starvation

`blink` (priority 1) and `worker` (priority 3) are both pinned to **Core 0**. Press **BOOT** to switch the worker from `vTaskDelay(10)` to a busy loop:

| Worker waits with | Worker priority 3 (higher) | Worker priority 1 (same) |
|---|---|---|
| `vTaskDelay(10)` | Everyone runs | Everyone runs |
| busy loop | **blink starves**, LED freezes | blink still runs (equal priorities take turns each tick) |
| | IDLE0 starves → **task watchdog** after ~5 s | IDLE0 starves → **task watchdog** after ~5 s |

The IDLE task (priority 0) is below both, so a task that never Blocks starves it either way. The **Task Watchdog** notices that IDLE0 hasn't run and prints an error. That's Chapter 19's topic; here we only see it.

**Hardware:** just the ESP32 (LED GPIO 2, BOOT button GPIO 0). No wiring.

#### [`Ch16_3_Priorities`](Part-2-Scheduling/Ch16_3_Priorities/Ch16_3_Priorities.ino)

```cpp
const UBaseType_t WORKER_PRIORITY = 3;   // try 3, then 1

xTaskCreatePinnedToCore(blinkTask,  "blink",  2048, NULL, 1,               NULL, 0);
xTaskCreatePinnedToCore(workerTask, "worker", 2048, NULL, WORKER_PRIORITY, NULL, 0);
```

Expected Serial Monitor output (busy loop, priority 3):

```
worker: vTaskDelay(10) · blink toggles/s: 2
>>> BOOT pressed: worker now uses a BUSY LOOP
worker: busy loop      · blink toggles/s: 0
E (12345) task_wdt: Task watchdog got triggered. The following tasks/users did not reset the watchdog in time:
E (12345) task_wdt:  - IDLE0 (CPU 0)
E (12345) task_wdt: Tasks currently running:
E (12345) task_wdt: CPU 0: worker
E (12345) task_wdt: CPU 1: loopTask
```

The exact `task_wdt` text depends on your core version. `loop()` runs on Core 1, so the status lines keep coming while Core 0 starves.

| Problem | Likely cause | Fix |
|---|---|---|
| No watchdog message | Worker on Core 1 (Arduino watches IDLE0 only by default) | Keep both tasks pinned to Core 0 |
| LED keeps blinking in busy mode | `WORKER_PRIORITY` is 1 | Expected: equal priorities take turns. Set it to 3 |
| Pressing BOOT does nothing | Button bounce read as two presses | Press once, firmly; the sketch prints every switch |

## Experiment 4: Core Pinning, One Core vs Two

Two "heavy" tasks each do the same amount of maths (about 1 s alone). Run A pins both to Core 1: they take turns and both finish after ~2 s. Run B puts one on each core: real parallel work, ~1 s.

The pin is the **last argument** of `xTaskCreatePinnedToCore()`. `xTaskCreate()` sets no pin: the task can run on either core.

| Core | Name | Runs by default |
|---|---|---|
| 0 | PRO_CPU | System tasks; the Wi-Fi/Bluetooth stack when enabled (Phase 2) |
| 1 | APP_CPU | `loopTask`: your Arduino code |

**Hardware:** just the ESP32. Press **EN** to run the test again.

#### [`Ch16_4_Core_Pinning`](Part-2-Scheduling/Ch16_4_Core_Pinning/Ch16_4_Core_Pinning.ino)

```cpp
//                                                       core ↓
xTaskCreatePinnedToCore(heavy, "heavyA", 4096, NULL, 1, NULL, 0);
xTaskCreatePinnedToCore(heavy, "heavyB", 4096, NULL, 1, NULL, 1);
```

Expected Serial Monitor output (your times will differ):

```
--- Run A: both on Core 1 ---
heavyA on core 1: 2010 ms
heavyB on core 1: 2012 ms
Run A total: 2013 ms
--- Run B: split across cores ---
heavyA on core 0: 1006 ms
heavyB on core 1: 1005 ms
Run B total: 1007 ms
Split is 2.0x faster. Press EN to run again.
```

| Problem | Likely cause | Fix |
|---|---|---|
| Run A is ~3x, not ~2x | `loop()` spinning on Core 1 at the same priority | Keep `vTaskDelete(NULL)` in `loop()` |
| Times far from 1 s | Different CPU speed or compiler | Tune `WORK`; only the ratio matters |
| Task watchdog message in Run B | Heavy task kept Core 0 busy too long | Keep one run under ~4 s (lower `WORK`) |

## Experiment 5: How Big a Stack? Measure It.

Every task has its own stack for local variables, function calls and `printf`. `uxTaskGetStackHighWaterMark(NULL)` returns the **least free stack ever seen**, in bytes on the ESP32. Size the stack from it: peak use + a safety margin.

**Hardware:** just the ESP32. Run the sketch three times, changing `STACK_BYTES`:

| `STACK_BYTES` | What happens |
|---|---|
| 4096 | Comfortable. Note the free bytes: peak use = 4096 − free |
| 2048 | Tight, or already overflowing, depending on how much `printf` needs |
| 1536 | Overflow: the ESP32 catches it, names the task and reboots |

#### [`Ch16_5_Stack_Size`](Part-2-Scheduling/Ch16_5_Stack_Size/Ch16_5_Stack_Size.ino)

```cpp
void bigTask(void *p) {
  for (;;) {
    char buf[1024];                    // lives on this task's stack
    snprintf(buf, sizeof buf, "t=%lu", millis());
    Serial.println(buf);
    Serial.printf("free: %u bytes\n", uxTaskGetStackHighWaterMark(NULL));
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}
xTaskCreate(bigTask, "big", STACK_BYTES, NULL, 1, NULL);   // bytes
```

Expected Serial Monitor output with 4096 (your numbers will differ):

```
t=1003
free: 2276 bytes  (peak use 1820 bytes)
```

With 1536:

```
***ERROR*** A stack overflow in task big has been detected.
Backtrace: 0x40083a8d:0x3ffb5f10 0x4008b2c1:0x3ffb5f30 ...
Rebooting...
```

Decoding that backtrace is part of Chapter 17 (Debugging).

| Problem | Likely cause | Fix |
|---|---|---|
| A different crash (e.g. `LoadProhibited`) instead of the overflow message | The overflow was so large it broke something before the check ran | Still a stack overflow. Increase the stack |
| Free bytes keep shrinking over time | Stack use depends on the path the code takes | The high-water mark only ever goes down. Run long enough to hit every path |

### Key ideas (Part 2)

- **The highest-priority Ready task always runs.** Equal priorities take turns each tick.
- **Priorities 0 to 24** on the ESP32. Use few levels; most tasks are fine at 1 or 2.
- **A task that never Blocks** starves lower priorities, IDLE included, and the task watchdog fires (Chapter 19).
- **Pin tasks** with `xTaskCreatePinnedToCore()` when timing matters. Core 0 is the system core.
- **Stack size is in bytes.** Start big, measure the high-water mark, then trim.

---

# Part 3: Tasks Talking

## Experiment 6: A Queue Between Two Tasks

`sensorTask` (Core 0) makes a value every 900 ms and sends it. `displayTask` (Core 1) receives it. A **queue** sits between them. `xQueueSend()` **copies** the value in, so no variable is shared and there's nothing to race on.

Press **BOOT** to change the consumer's speed: **FAST → SLOW → STOPPED**.

| Consumer | What you see |
|---|---|
| FAST | Queue nearly empty; the consumer is Blocked in `xQueueReceive()` most of the time |
| SLOW | The queue fills: `queue full, dropped` |
| STOPPED | Five values wait; everything else is dropped |

The temperature is simulated so this runs on the bare board. Experiment 9 sends real DHT22 readings the same way.

#### [`Ch16_6_Queue`](Part-3-Tasks-Talking/Ch16_6_Queue/Ch16_6_Queue.ino)

```cpp
QueueHandle_t q = xQueueCreate(5, sizeof(float));   // 5 slots

// producer
if (xQueueSend(q, &temp, 0) != pdTRUE)              // 0 = don't wait if full
  Serial.println("queue full, dropped");

// consumer
xQueueReceive(q, &t, portMAX_DELAY);                // Block until data arrives
```

Expected Serial Monitor output (SLOW):

```
[sensor]  sent 27.1 C · in queue: 4
[display] got 26.9 C
[sensor]  sent 27.2 C · in queue: 5
[sensor]  queue full, dropped 27.3 C
```

| Problem | Likely cause | Fix |
|---|---|---|
| Never "queue full" | Consumer still FAST | Press BOOT once for SLOW |
| Values arrive late | Queue full of old values | That's what a full queue means. Keep the consumer faster than the producer, or send with a timeout |

## Experiment 7: A Mutex for Serial and a Shared Counter

Task A (Core 0) and task B (Core 1) run at the same moment. Each prints 6 lines built from several `Serial.print()` calls, then adds 1 to a shared `count` 100,000 times. The test runs twice: **without** and **with** a mutex.

| | Without mutex | With mutex |
|---|---|---|
| Counter | **Short of 200,000** every time | Exactly 200,000 |
| Lines | Sometimes mixed: `[A] line [B] line 0` | Always whole |

`count++` is three steps: read, add, write back. When both cores read the same value, both write back +1, and one increment is lost. That's a **race condition**.

> **Honest detail:** in core 3.x each single `Serial.print()` call is already locked. A line only breaks *between* calls, so mixed lines appear only sometimes. The counter fails every time.

#### [`Ch16_7_Mutex_Serial`](Part-3-Tasks-Talking/Ch16_7_Mutex_Serial/Ch16_7_Mutex_Serial.ino)

```cpp
SemaphoreHandle_t lock = xSemaphoreCreateMutex();

xSemaphoreTake(lock, portMAX_DELAY);   // take the key (or wait, Blocked)
count++;
xSemaphoreGive(lock);                  // give it back
```

Expected Serial Monitor output (the first half varies):

```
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
```

> **A mutex is not a binary semaphore.** A mutex has an **owner** (only the task that took it may give it back) and **priority inheritance**. Use a mutex to guard a shared resource: Serial, the I2C bus, SPI. Use a semaphore to **signal** (Experiment 8).

| Problem | Likely cause | Fix |
|---|---|---|
| Counter is right without the mutex | Both tasks on the same core and the race window was missed | Keep A on Core 0 and B on Core 1 |
| Lines never mix | Serial's own per-call lock | Expected sometimes. Press EN to run again |

## Experiment 8: The ISR Rings the Bell, a Task Does the Work

An interrupt service routine (ISR) must be tiny: no `Serial`, no `delay()`, no I2C (callback: Chapter 10). So the BOOT-button ISR only **gives a binary semaphore**. `buttonTask` waits Blocked on it (0% CPU) and does the slow work when it wakes.

```
BOOT press → ISR (a few µs) → xSemaphoreGiveFromISR() → buttonTask wakes → Serial, debounce, ...
```

**The bounce problem:** a mechanical button bounces, so one press can fire the ISR several times. The task ignores gives that come within 50 ms of the last accepted press. The debounce lives in the task, where time is cheap.

**Hardware:** just the ESP32 (BOOT button GPIO 0). No wiring.

#### [`Ch16_8_ISR_Semaphore`](Part-3-Tasks-Talking/Ch16_8_ISR_Semaphore/Ch16_8_ISR_Semaphore.ino)

```cpp
SemaphoreHandle_t btnSem = xSemaphoreCreateBinary();

void IRAM_ATTR onBoot() {                       // ISR: tiny
  BaseType_t woken = pdFALSE;
  xSemaphoreGiveFromISR(btnSem, &woken);
  if (woken) portYIELD_FROM_ISR();              // switch to the woken task right away
}

void buttonTask(void *p) {
  for (;;) {
    xSemaphoreTake(btnSem, portMAX_DELAY);      // Blocked until the ISR gives
    // slow work is fine here
  }
}
```

Expected Serial Monitor output:

```
buttonTask waiting on btnSem...
press #1 · ISR fired 3 times so far
  bounce ignored (2 ms after the last press)
  bounce ignored (5 ms after the last press)
press #2 · ISR fired 4 times so far
```

Set `DEBOUNCE_MS` to 0 to see every bounce counted as a press.

| Problem | Likely cause | Fix |
|---|---|---|
| "ISR fired" goes up by 1 per press, no bounces | Your board has a capacitor on the BOOT button | Fine: the hardware filters the bounce |
| A press counted on release | Bounce on the rising edge, more than 50 ms later | Raise `DEBOUNCE_MS` to 80–100 |
| Crash in the ISR | `Serial.print()` or `delay()` added to the ISR | Keep the ISR to the semaphore give; do the work in the task |

### Key ideas (Part 3)

- **Queue = pass data.** It copies values, so no variable is shared.
- **Mutex = guard a shared resource.** One owner at a time, with priority inheritance.
- **Binary semaphore = signal.** Ideal from an ISR: give and get out.
- **Blocked tasks cost nothing.** A task waiting on a queue or semaphore uses no CPU.

---

# Part 4: The Lab

## Experiment 9: Sensor on Core 0 → Queue → Display on Core 1

Everything from this chapter, working together. It brings back the **DHT22** from Chapter 11 and the **I2C OLED** from Chapter 13.

| Piece | Where | Job |
|---|---|---|
| `sensorTask` | Core 0 · priority 2 | Reads the DHT22 every 2 s with `vTaskDelayUntil()`, sends a `Reading` into the queue |
| `readingQ` | — | Holds up to 5 `Reading`s, copied in and out |
| `displayTask` | Core 1 · priority 1 | Blocks on `xQueueReceive()`, draws each reading on the OLED. The only task that touches I2C, so the OLED needs no mutex |
| `logMutex` | — | Both tasks log to Serial through it, one whole line at a time |
| `loopTask` | — | Nothing left to do: deletes itself |

Every 10 readings both tasks print their free stack (callback: Experiment 5).

#### Wiring

**DHT22** (module with the pull-up on board):

| DHT22 pin | ESP32 pin |
|---|---|
| VCC | 3V3 |
| DATA | GPIO 27 |
| GND | GND |

**1.3" I2C OLED, SH1106 128×64** (same as Chapter 13):

| OLED pin | ESP32 pin |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |

> **Why GPIO 27 and not GPIO 15 like Chapter 11?** GPIO 15 is a strapping pin. GPIO 27 is free of boot side effects (same choice as Chapter 15).

#### Libraries

Install from the Library Manager:

| Library | Author |
|---|---|
| DHT sensor library | Adafruit (also installs *Adafruit Unified Sensor*) |
| U8g2 | oliver |

#### [`Ch16_9_Lab_Sensor_Display`](Part-4-Lab-Sensor-Display/Ch16_9_Lab_Sensor_Display/Ch16_9_Lab_Sensor_Display.ino)

```cpp
struct Reading { float temp; float hum; uint32_t n; };
readingQ = xQueueCreate(5, sizeof(Reading));
logMutex = xSemaphoreCreateMutex();

xTaskCreatePinnedToCore(sensorTask,  "sensor",  4096, NULL, 2, NULL, 0);
xTaskCreatePinnedToCore(displayTask, "display", 4096, NULL, 1, NULL, 1);
```

Expected Serial Monitor output:

```
[core 1] setup: queue, mutex and 2 tasks created
[core 0] sensor: 27.4 C  62 % -> queue (#1)
[core 1] display: drew #1
[core 0] sensor: 27.5 C  62 % -> queue (#2)
[core 1] display: drew #2
...
[core 0] sensor free stack: 2600 bytes
[core 1] display free stack: 2900 bytes
```

The OLED shows the temperature, humidity, the reading number and "core 1".

| Problem | Likely cause | Fix |
|---|---|---|
| `sensor: read failed` | DATA not on GPIO 27, or no pull-up | Check the wiring; a bare DHT22 sensor needs a 10 kΩ pull-up from DATA to 3V3 |
| OLED stays blank | Wrong address or driver | This sketch is for the SH1106 at 0x3C. Run the Chapter 13 I2C scanner. For an SSD1306, change the U8g2 constructor |
| Degree sign shows as a box | Font without the `°` glyph | Keep a `_tf` font (e.g. `u8g2_font_helvB18_tf`) |
| Serial lines mixed | A log printed without the mutex | Log only through `logLine()` |

### Key ideas (Part 4)

- **One task per job**, each with its own loop and its own timing.
- **Queues between tasks**, so nothing is shared.
- **A mutex around anything shared** (here, Serial). The OLED belongs to one task, so it needs none.
- **Producer on Core 0, consumer on Core 1.** In Phase 2, a Wi-Fi upload task joins them.
- **Gotcha:** the DHT library turns interrupts off for a few ms during each read. Harmless here; timing-critical code can notice it.

---

## Chapter 16 summary

| # | Experiment | New API | Lesson |
|---|---|---|---|
| 1 | Hello, tasks | `xTaskCreate()` · `pcTaskGetName()` · `xPortGetCoreID()` | `loop()` was a task all along |
| 2 | vTaskDelay vs busy | `vTaskDelay()` · `vTaskDelayUntil()` | Block the task, not the CPU |
| 3 | Priorities | `uxTaskPriorityGet()` | A task that never waits starves the others |
| 4 | Core pinning | `xTaskCreatePinnedToCore()` | Two cores, half the time |
| 5 | Stack size | `uxTaskGetStackHighWaterMark()` | Bytes on the ESP32; measure it |
| 6 | Queue | `xQueueCreate()` · `xQueueSend()` · `xQueueReceive()` | Copy data, don't share it |
| 7 | Mutex | `xSemaphoreCreateMutex()` · `xSemaphoreTake()` / `Give()` | One owner at a time |
| 8 | ISR → semaphore | `xSemaphoreCreateBinary()` · `xSemaphoreGiveFromISR()` | Signal fast, work in a task |
| 9 | The lab | all of the above | Sensor → queue → display |

### Six gotchas to remember

1. **Never return from a task.** Loop forever, or `vTaskDelete(NULL)`.
2. **`xTaskCreate()` doesn't pin.** The task can run on either core.
3. **Stack size is in bytes** on the ESP32. Measure it.
4. **No slow work in an ISR.** Give a semaphore and get out.
5. **Busy loops starve lower priorities**, IDLE0 included, and the watchdog fires (Chapter 19).
6. **Some libraries pause interrupts** (the DHT library, a few ms per read).

Next: **Chapter 17, Debugging.** Tasks fail in new ways: stack overflows, watchdogs, backtraces. Next, we learn to read them.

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
