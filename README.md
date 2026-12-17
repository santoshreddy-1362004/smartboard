# ESP32 Smart Board Automation

> **Working prototype:** this repository contains the tested hardware and software prototype shown below.

![ESP32 smart switching board prototype](public/image.png)

An ESP32-based smart home controller for switching a light and controlling a fan over WiFi. The device creates its own access point, serves a responsive web interface, and uses relay control plus zero-cross triac dimming for AC fan speed adjustment.

## Features

- ESP32 access point mode for direct phone or laptop connection
- Web-based control panel for light and fan control
- Relay switching for on/off control
- Triac phase-angle dimming for fan speed control
- Real-time status endpoint for app or UI sync
- Simple browser-based interface with no cloud dependency

## Project Overview

This project combines embedded firmware, basic networking, and hardware control:

- The ESP32 starts a WiFi access point named `ESP32-SmartHome`
- A built-in web server listens on port `80`
- The browser UI sends HTTP GET requests such as `/light?state=on` and `/fan?speed=75`
- The ESP32 updates relay outputs and fan speed state in response
- A zero-cross detector interrupt and triac timing table are used to dim the AC fan safely

## How It Works

1. The user connects to the ESP32 access point.
2. The user opens the web interface in a browser.
3. The UI sends requests to the ESP32 endpoints.
4. The ESP32 updates relay pins for light and fan on/off control.
5. For fan speed changes, the ESP32 maps `0-100%` to `0-7` dimming levels.
6. The zero-cross interrupt triggers triac firing at the correct delay after each AC cycle.

## Hardware Used

- ESP32 development board
- Relay module for light control
- Relay module for fan enable/disable
- Triac dimmer circuit for AC fan speed control
- Zero-cross detector circuit

## Pin Mapping

| Signal | ESP32 Pin | Purpose |
| --- | --- | --- |
| `RELAY_K1` | GPIO 14 | Light relay, active LOW |
| `RELAY_K2` | GPIO 25 | Fan relay, active LOW |
| `TRIAC2_PIN` | GPIO 26 | Triac trigger output |
| `ZVC2_PIN` | GPIO 27 | Zero-cross detector input |

## Web Endpoints

| Endpoint | Example | Description |
| --- | --- | --- |
| `/` | `http://192.168.4.1/` | Loads the control dashboard |
| `/light?state=on` | `GET /light?state=on` | Turns the light on |
| `/light?state=off` | `GET /light?state=off` | Turns the light off |
| `/fan?state=on` | `GET /fan?state=on` | Turns the fan relay on |
| `/fan?state=off` | `GET /fan?state=off` | Turns the fan relay off |
| `/fan?speed=75` | `GET /fan?speed=75` | Sets fan speed to 75% |
| `/status` | `GET /status` | Returns current JSON status |

## Fan Speed Mapping

The fan slider uses a simple mapping from web input to triac timing:

| Slider Value | Brightness Level | Delay (`us`) |
| --- | --- | --- |
| `0%` | `0` | `8000` |
| `14%` | `1` | `7000` |
| `29%` | `2` | `6000` |
| `43%` | `3` | `5000` |
| `57%` | `4` | `4000` |
| `71%` | `5` | `3000` |
| `86%` | `6` | `1500` |
| `100%` | `7` | `500` |

## File Structure

- `esp32_wifi_dimmer.ino` - Main ESP32 firmware with web server and AC load control
- `control.html` - Standalone browser UI for controlling an ESP32 from another device
- `index.html` - Alternate UI; its send-command function is currently a placeholder

`SETUP_GUIDE.md` is kept locally for detailed setup and wiring instructions and is intentionally excluded from Git/GitHub.

## Setup

1. Open `esp32_wifi_dimmer.ino` in Arduino IDE.
2. Select the correct ESP32 board and port.
3. Upload the sketch to the board.
4. Open the Serial Monitor at `115200` baud.
5. Connect your phone or laptop to the `ESP32-SmartHome` WiFi network.
6. Open the IP address shown in Serial Monitor, usually `http://192.168.4.1`.

## Using the Web UI

The built-in page provides:

- A light on/off switch
- A fan on/off switch
- A fan speed slider from `0` to `100`
- A live status message after each command

### Standalone control page

`control.html` is useful when you want to open the control UI separately from the ESP32 firmware rather than using the page built into `esp32_wifi_dimmer.ino`. Open it in a browser, enter the ESP32 IP address, and use the light, fan, and speed controls. It sends requests to the ESP32's `/light` and `/fan` endpoints.

If the ESP32 is in access-point mode, the usual address is `192.168.4.1`.

## Skills Demonstrated

- Embedded C/C++ programming for ESP32
- WiFi access point configuration
- HTTP server and REST-style endpoint handling
- GPIO relay switching
- Interrupt-driven control
- AC dimming using triac timing and zero-cross detection
- Embedded UI integration

## Notes

- This project is designed for AC load control, so wiring and insulation should be handled carefully.
- Use proper relay and triac driver circuits rated for your load.
- The ESP32 and client device must be on the same access point when using the built-in web server.

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for full details.