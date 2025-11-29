# 🐾 PetFeeder IoT – Smart Pet Feeder (ESP32)

A robust, safe, and IoT-connected automatic pet feeder.  
Built on the ESP32 with a focus on **stability**, **precise time synchronization**, **asynchronous control**, and **real engineering solutions** for hardware that runs 24/7.

---

## 🌟 Key Features

- **Automatic NTP time sync** (RTC without battery → always accurate).
- **Clean DAC audio** with no interference to the servo.
- **Brownout-safe motor logic** using sequenced activation.
- **Double-Click Safety** for manual feed triggers.
- **Remote control via MQTT** (Mosquitto).
- Supports **MicroSD**, **I2C sensors**, and ultrasonic distance.
- PCB-ready design architecture.

---

# ⚙️ Engineering Architecture & Solutions

## ✅ 1. Precise Internet Time Sync (NTP)

The system connects to Wi-Fi and automatically syncs with an NTP server.  
This ensures:

- Accurate schedules down to the second  
- No time loss after power cuts  
- RTC chip without battery still keeps correct time

---

## ✅ 2. Anti-Brownout Logic & Noise Isolation

### The original problem  
Audio + servo activation together caused **current spikes**, vibration, and occasional brownouts.

### Implemented solutions

- 🔊 **DAC Audio Output (GPIO 25)**  
  Clean analog signal with no electrical noise.

- 🔄 **Safe Dispensing Sequence**

Prevents simultaneous current peaks.

- ✔ Servo moves smoothly with no jitter.

---

## ✅ 3. Trigger Logic & Safety (Double Click)

| Trigger | Logic | Safety |
|--------|--------|--------|
| **Manual Touch** | First tap asks *“Are you sure?”* | Second tap within 5 s confirms |
| **Cooldown** | 10 s after any dispense | Prevents rapid re-activation |
| **Scheduled** | Handles chained skips (`SKIP_MEAL`) | Correctly iterates JSON schedule |

---

# 🔌 Complete Pinout (PCB-Ready)

<details>
<summary><strong>Click to expand pinout</strong></summary>

| Component        | Signal        | GPIO | Protocol | Notes |
|------------------|---------------|------|----------|-------|
| **Servo Motor**  | Signal        | 14   | PWM      | Feeder gate and agitator |
| **Buzzer**       | + Pin         | 25   | DAC0     | Clean audio output |
| **Ultrasonic**   | Trig / Echo   | 32 / 33 | Digital | Measures kibble level |
| **Touch Sensor** | IO            | 13   | Digital  | With `INPUT_PULLDOWN` |
| **I2C Bus**      | SDA / SCL     | 21 / 22 | I2C     | RTC, LCD, BH1750 |
| **MicroSD**      | CS, SCK, MISO, MOSI | 5, 18, 19, 23 | SPI | Slow SPI (4 MHz) for stability |
| **Power**        | 5V            | External | — | External power bank recommended |

</details>

---

# 📡 MQTT Communication API

The device uses the public broker:test.mosquitto.org

It **publishes status every 3 seconds** and listens for remote commands.

---

## Publish (Device Status)

| Type | Topic | Example Payload |
|------|-------|----------------|
| **Status** | `/petfeeder/IOTeam/estado` | `{ "time": "17:30", "bowl": "Full", "nightMode": false }` |

---

## Subscribe (Commands)

| Type | Topic | Payload | Description |
|------|--------|---------|-------------|
| **Command** | `/petfeeder/IOTeam/comandos` | `FEED` or `SKIP_MEAL` | Force or skip feeding |
| **Schedule** | `/petfeeder/IOTeam/horarios` | `["08:00","17:30"]` | Set feeding schedule |

---

# Why This Design Works So Well

- Optimized to prevent real-world electrical faults  
- Time sync independent of RTC battery  
- Safe double-confirmation triggers  
- Stable dispensing even with narrow spouts or physical bottlenecks  
- Fully compatible with PCB production  

SAID & IOTEAM november2025






