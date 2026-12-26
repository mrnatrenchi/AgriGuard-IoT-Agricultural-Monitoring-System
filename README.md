# AgriGuard

**IoT-Based Agricultural Monitoring & Security System** — an academic ESP8266 + Blynk project that watches a field for rising water levels and, after dark, sweeps an ultrasonic "radar" to detect intruders, sending alerts straight to a phone.

![AgriGuard hardware design](docs/agriguard-hardware.jpg)

## How it works

| Subsystem | What it does |
| --- | --- |
| **Flood monitoring** | A water-level sensor (A0) is mapped to 0–100% and streamed to Blynk (`V1`). At **≥ 40%** the blue LED and buzzer pulse as a warning; at **≥ 70%** they stay on and a `flood_alert` push notification is sent once. |
| **Night security radar** | An LDR switches the radar on only when it is dark. A servo sweeps an HC-SR04 ultrasonic sensor 0° → 180° → 0° in 15° steps every second. |
| **Intruder alerts** | Any object closer than **30 cm** triggers the red LED, a high-pitch buzzer, the Blynk status pin (`V2`), and a single `intruder_alert` notification with the measured distance. |
| **Remote control** | A Blynk switch (`V3`) lets the owner manually disable the radar; a Blynk LCD widget (`V0`) shows live status (`Scanning…`, `Status: Safe`, `INTRUDER! xx cm`). |

The sweep loop keeps calling `Blynk.run()` and `yield()` between servo steps, so the ESP8266 stays connected while scanning.

## Hardware

| Component | ESP8266 pin |
| --- | --- |
| HC-SR04 ultrasonic — TRIG | GPIO5 (D1) |
| HC-SR04 ultrasonic — ECHO | GPIO4 (D2) |
| Servo motor (radar sweep) | GPIO14 (D5) |
| LDR light sensor (digital) | GPIO12 (D6) |
| Blue LED (flood) | GPIO13 (D7) |
| Red LED (intruder) | GPIO15 (D8) |
| Buzzer | GPIO2 (D4) |
| Water-level sensor | A0 |

## Blynk setup

| Virtual pin | Widget |
| --- | --- |
| `V0` | LCD (status text) |
| `V1` | Gauge / value display — water level % |
| `V2` | LED — intruder status |
| `V3` | Switch — radar on / manual off |

Create two events in your Blynk template: `flood_alert` and `intruder_alert`.

## Getting started

1. Install the **ESP8266** board package and the **Blynk** library in the Arduino IDE.
2. Open `AgriGuard/AgriGuard.ino`.
3. Replace `YOUR_TEMPLATE_ID`, `YOUR_BLYNK_AUTH_TOKEN`, `YOUR_WIFI_SSID`, and `YOUR_WIFI_PASSWORD` with your own values.
4. Select your NodeMCU / ESP8266 board and upload.

> Keep real credentials out of version control.

## Author

**Marian Mindoro** — BS Computer Engineering, Batangas State University
Academic IoT team project.
