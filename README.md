# SwitchGen

Wireless switching for lights, fans and plug sockets, built on ESP32 and ESP8266 with ESP-NOW. By Digital Dreamers.

![SwitchGen kit](img/product-kit.jpg)

## Features

- One ESP32 center controller driving three ESP8266 relay nodes over ESP-NOW (no router needed)
- Bluetooth or WiFi mode, selected by a hardware switch read at boot
- WiFi setup page on the controller's own access point
- IR remote toggle on each node
- Custom PCBs

## System overview

```
Phone ── Bluetooth or WiFi ──> ESP32 Center Controller
                                   │ ESP-NOW
                 ┌─────────────────┼─────────────────┐
                 v                 v                 v
              Fan node         Light node        Plug node
                 ^                 ^                 ^
                 └──────────── IR remote ────────────┘
```

## Hardware

![SwitchGen PCBs](img/pcbs.jpg)

| Unit | Board | Main parts |
|---|---|---|
| Center controller | ESP32 DevKit | Mode switch, reset button, LCD |
| Fan, light and plug nodes | NodeMCU ESP8266 | Relay, IR receiver |

### Pins

| Unit | Pin | Function |
|---|---|---|
| Center controller | GPIO13 | Mode select: LOW = Bluetooth, HIGH = WiFi |
| Nodes | D1 (GPIO5) | Relay |
| Nodes | D2 (GPIO4) | IR receiver |

## Commands

| Value | Action |
|---|---|
| `1` / `0` | Fan on / off |
| `2` / `3` | Light on / off |
| `4` / `5` | Plug on / off |
| `124` / `35` | All on / off (web `/send` only) |
| `99` | Connection test (web `/send` only) |

## Getting started

### Requirements

- Arduino IDE with the ESP32 and ESP8266 board packages
- Libraries: `ESPAsyncWebServer`, `AsyncTCP`, `IRremote`

### Flash

1. Upload each node sketch and note the MAC address printed on the Serial Monitor (115200 baud).
2. Put the three MAC addresses into `receiverMAC1` to `receiverMAC3` in `CenterController.ino`.
3. Upload the controller sketch. If it does not fit, choose the **Huge APP** partition scheme.

### Use

**Bluetooth mode:** pair with `ESP32test` and send a digit from a Bluetooth serial terminal app.

**WiFi mode, first run:** join the `Center Controller` network (password `12345678`), open `http://192.168.4.1` and save your WiFi details. The controller restarts and connects.

**Web commands:** while the setup access point is running, open `http://192.168.4.1/send?val=1`.

## Project structure

```
├── CenterController/CenterController.ino
├── FanController/FanController.ino
├── LightController/LightController.ino
├── PlugController/PlugController.ino
├── img/
└── README.md
```

## Demo

![Demo setup](img/demo-setup.jpg)

## Known limitations

- After the controller joins a saved WiFi network, it does not start a web server, so web commands only work on the setup access point.
- Nodes alternate between WiFi channels 1 and 11 every 100 ms, so some commands can be missed.
- `Success` on the controller's Serial Monitor means the message was queued, not that the node received it.
- An IR press toggles only after the node has received some other IR signal first.
- The web endpoints have no authentication, and the access point uses a default password.

## Safety

The nodes switch mains voltage. Disconnect power before opening or wiring a unit, keep it fully enclosed, and check that the relay and wiring are rated for the load. Do not connect USB to a board while it is powered from mains unless the supply is confirmed to be isolated.
