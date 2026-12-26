# SwichGen

SwichGen is a multi-device smart-switch project built around an ESP32 center
controller and three ESP8266 relay receivers. The center controller sends
commands to the receivers over ESP-NOW. It can accept commands over Bluetooth
or, in Wi-Fi mode, from a small captive portal.

## Project layout

| Path | Purpose |
| --- | --- |
| `firmware/Center_controller/full_code_1_with_wifiManager1.1/full_code_1_with_wifiManager1.1.ino` | ESP32 center controller |
| `firmware/FanCode/FanCode.ino` | ESP8266 fan receiver |
| `firmware/LightCode/LightCode.ino` | ESP8266 bulb receiver |
| `firmware/PlucgCode/PlucgCode.ino` | ESP8266 plug receiver |
| `img/` | Project photos |

## Hardware

- One ESP32 development board for the center controller
- Three ESP8266 development boards, one per relay receiver
- Relay modules and the loads they control
- An IR receiver for each ESP8266 receiver
- An IR remote

The receiver sketches use the board pin labels `D1` for the relay and `D2` for
the IR receiver. The center controller reads its operating mode from GPIO 13:
LOW selects Bluetooth mode and HIGH selects Wi-Fi mode.

> **Electrical safety:** Mains-powered loads and relay modules can cause
> electric shock or fire. Disconnect power while wiring, use properly rated
> and enclosed hardware, and have mains wiring checked by a qualified person.

## Software setup

1. Install the Arduino IDE and the ESP32 and ESP8266 board packages.
2. Install the `ESPAsyncWebServer` library for the center controller.
3. Select the matching board and port for each sketch.
4. Update the three `receiverMAC` addresses in the center-controller sketch
   with the station MAC addresses printed by the receiver sketches.
5. Upload the center-controller sketch to the ESP32 and upload each receiver
   sketch to its corresponding ESP8266.

The center controller also uses the ESP32 core's `WiFi`, `esp_now`,
`BluetoothSerial`, `Preferences`, and `DNSServer` libraries. The receiver
sketches use the ESP8266 core's `ESP8266WiFi` and `espnow` libraries, plus
`IRremote`.

## Operating modes

### Bluetooth

Set GPIO 13 LOW before startup. Connect to the Bluetooth device named
`ESP32test` and send a single numeric character to transmit that command to
all three receivers.

### Wi-Fi captive portal

Set GPIO 13 HIGH before startup. If no saved network credentials are found,
the controller creates an access point named `Center Controller` with the
default password `12345678`. Connect to it and open `192.168.4.1` to configure
Wi-Fi credentials. The controller saves them and restarts.

In Wi-Fi mode, the controller also exposes `/send?val=<number>` for sending a
numeric command over ESP-NOW.

### Command values

The center controller sends each command to all three receivers. The receiver
sketches recognize these values:

| Device | Command values described in the sketch |
| --- | --- |
| Fan | `0` = OFF, `1` = ON |
| Bulb | `2` = ON, `3` = OFF |
| Plug | `4` = ON, `5` = OFF |
| All receivers | `35` = OFF, `124` = ON |
| All receivers | `99` = test message |

The receiver sketches also listen for IR remote signals to toggle their
respective relay.

## Notes

- Replace the example receiver MAC addresses in the center-controller sketch
  with the addresses for your own boards.
- The Wi-Fi access-point password shown above is a default in the firmware;
  change it before deployment.
- Verify relay polarity and the physical ON/OFF behavior with the actual
  hardware before connecting a load. Relay modules may be active-low, and the
  receiver sketches drive the relay pin LOW when their internal state is ON.
