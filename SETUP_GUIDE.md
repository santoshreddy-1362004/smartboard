# 🚀 ESP32 Smart Home Setup Guide

## 📋 Complete Flow Explanation

```
┌─────────────────┐
│   Web Browser   │ User moves slider to 75%
│   (control.html)│
└────────┬────────┘
         │
         │ 1. JavaScript sends HTTP GET request
         │    URL: http://192.168.1.100/fan?speed=75
         ▼
┌─────────────────────┐
│   WiFi Network      │
│   (Your Router)     │
└─────────┬───────────┘
          │
          │ 2. Request reaches ESP32 Web Server
          ▼
┌────────────────────────────────────┐
│  ESP32 (192.168.1.100)             │
│  ┌──────────────────────────────┐  │
│  │ WebServer.handleClient()     │  │
│  │   ↓                          │  │
│  │ handleFan() function         │  │
│  │   - Receives: speed=75       │  │
│  │   - Parses: 75               │  │
│  │   - Maps: 75 → brightness 5  │  │ 3. Maps 0-100 to 0-7
│  │   - Sets: brightness2 = 5    │  │    Formula: map(75, 0, 100, 0, 7) = 5
│  └──────────┬───────────────────┘  │
│             │                      │
│             ▼                      │
│  ┌──────────────────────────────┐  │
│  │ loop() function              │  │
│  │   - Waits for zero-cross     │  │ 4. Triac firing logic
│  │   - Delays: dimDelay[5] μs   │  │    Uses dimDelay[5] = 3000 μs
│  │   - Fires TRIAC              │  │
│  └──────────┬───────────────────┘  │
└─────────────┼───────────────────────┘
              │
              │ 5. Digital signals
              ▼
    ┌─────────────────────┐
    │  TRIAC (Pin 26)     │ Controls AC power to fan
    │  RELAY (Pin 25)     │ ON/OFF switch
    └─────────┬───────────┘
              │
              ▼
         ┌────────┐
         │   FAN  │ Runs at ~63% speed
         └────────┘
```

## 🔢 Value Mapping Explained

### Slider Range (Web) → Triac Brightness (Hardware)

| Web Slider | ESP32 Brightness | Delay (μs) | Fan Speed |
|------------|------------------|------------|-----------|
| 0%         | 0                | 8000       | OFF       |
| 14%        | 1                | 7000       | Very Low  |
| 29%        | 2                | 6000       | Low       |
| 43%        | 3                | 5000       | Medium-   |
| 57%        | 4                | 4000       | Medium    |
| 71%        | 5                | 3000       | Medium+   |
| 86%        | 6                | 1500       | High      |
| 100%       | 7                | 500        | Full      |

**The mapping happens in ESP32 code:**
```cpp
brightness2 = map(speed, 0, 100, 0, 7);
// Example: map(75, 0, 100, 0, 7) = 5
```

## 📡 HTTP Request Examples

### Light Control
```
Turn ON:  http://192.168.1.100/light?state=on
Turn OFF: http://192.168.1.100/light?state=off
```

### Fan Control
```
Turn ON:       http://192.168.1.100/fan?state=on
Turn OFF:      http://192.168.1.100/fan?state=off
Set Speed 50%: http://192.168.1.100/fan?speed=50
Set Speed 100%: http://192.168.1.100/fan?speed=100
```

### Get Status (for app sync)
```
Get JSON status: http://192.168.1.100/status
Response: {"light":true,"fan":true,"speed":75}
```

## 🛠️ Setup Steps

### 1️⃣ Upload ESP32 Code

1. Open `esp32_wifi_dimmer.ino` in Arduino IDE
2. Change WiFi credentials:
   ```cpp
   const char* ssid = "YOUR_WIFI_NAME";
   const char* password = "YOUR_WIFI_PASSWORD";
   ```
3. Select board: **ESP32 Dev Module**
4. Upload code
5. Open Serial Monitor (115200 baud)
6. Note the IP address shown (e.g., `192.168.1.100`)

### 2️⃣ Test Web Interface

**Option A: Direct from ESP32**
- Open browser: `http://192.168.1.100` (use your ESP32's IP)

**Option B: Standalone HTML file**
- Open `control.html` in browser
- Enter ESP32 IP in the input field
- Test controls

### 3️⃣ Create Mobile App (MIT App Inventor)

1. **Create WebViewer App:**
   ```
   Components:
   - WebViewer1 (covers full screen)
   
   Blocks:
   - When Screen1.Initialize
     - Set WebViewer1.HomeUrl to "http://192.168.1.100"
   ```

2. **Or use HTTP requests directly:**
   ```
   Components:
   - Button_LightON
   - Button_LightOFF
   - Button_FanON
   - Slider_FanSpeed
   - Web1 component
   
   Blocks:
   - When Button_LightON.Click
     - Set Web1.Url to "http://192.168.1.100/light?state=on"
     - Call Web1.Get
   
   - When Slider_FanSpeed.PositionChanged
     - Set Web1.Url to "http://192.168.1.100/fan?speed=" + Slider_FanSpeed.ThumbPosition
     - Call Web1.Get
   ```

## ⚡ How Triac Knows the Slider Value

The triac doesn't "know" anything directly. Here's the chain:

1. **Slider moved to 75%** → JavaScript detects change
2. **HTTP request sent** → `GET /fan?speed=75`
3. **ESP32 receives** → Web server parses URL parameter
4. **Value mapped** → `brightness2 = map(75, 0, 100, 0, 7)` = 5
5. **Variable stored** → `brightness2 = 5` in memory
6. **Loop checks** → Every iteration checks `brightness2`
7. **Triac fires** → Uses `dimDelay[brightness2]` = `dimDelay[5]` = 3000μs
8. **AC phase cut** → Triac turns on 3000μs after zero-cross
9. **Fan runs** → At reduced speed

## 🔌 Pin Connections (from your code)

```
Light (K1):
- RELAY_K1 → Pin 14 (Active LOW)

Fan (K2):
- RELAY_K2 → Pin 25 (Active LOW)
- TRIAC2   → Pin 26 (PWM trigger)
- ZVC2     → Pin 27 (Zero-cross detector input)
```

## 🌐 Network Requirements

- ESP32 and phone must be on **same WiFi network**
- Router must allow device-to-device communication (most do)
- If using MIT App Inventor WebViewer, internet needed for first load only
- For direct HTTP requests, no internet needed after app is built

## 🐛 Troubleshooting

**Can't connect to ESP32:**
- Check Serial Monitor for correct IP
- Ping ESP32: `ping 192.168.1.100`
- Ensure phone on same WiFi network
- Try disabling firewall temporarily

**Slider works but fan doesn't change speed:**
- Check zero-cross detector circuit (Pin 27)
- Verify triac circuit (Pin 26)
- Use Serial Monitor to debug: add `Serial.println(brightness2);`

**Relay clicks but no dimming:**
- Zero-cross detector not working
- Triac circuit issue
- Check AC wiring

## 📱 MIT App Inventor Simple Blocks

```
┌─────────────────────────────────────┐
│ When Screen1.Initialize             │
│   └─ Set WebViewer1.HomeUrl to      │
│      "http://192.168.1.100"         │
└─────────────────────────────────────┘

OR for custom UI:

┌─────────────────────────────────────┐
│ When Button_LightToggle.Click       │
│   └─ If light_is_on then            │
│       └─ Set Web1.Url to            │
│          "http://192.168.1.100/     │
│           light?state=off"          │
│       └─ Call Web1.Get              │
│     else                            │
│       └─ Set Web1.Url to            │
│          "http://192.168.1.100/     │
│           light?state=on"           │
│       └─ Call Web1.Get              │
└─────────────────────────────────────┘

┌─────────────────────────────────────┐
│ When HorizontalSlider1.             │
│      PositionChanged                │
│   └─ Set Web1.Url to                │
│      join "http://192.168.1.100/    │
│            fan?speed="              │
│            HorizontalSlider1.       │
│            ThumbPosition            │
│   └─ Call Web1.Get                  │
└─────────────────────────────────────┘
```

## ✅ Testing Checklist

- [ ] ESP32 connects to WiFi and shows IP
- [ ] Can access web page from computer browser
- [ ] Light switch works
- [ ] Fan switch works
- [ ] Fan speed slider changes fan speed
- [ ] Can access from phone browser
- [ ] MIT App Inventor app loads page
- [ ] All controls work from app

## 🎯 Summary

**Question: How does triac know slider range?**

**Answer:** 
1. Slider sends HTTP request with value 0-100
2. ESP32 web server receives and parses it
3. Code maps 0-100 → 0-7 using `map()` function
4. Stores in `brightness2` variable
5. `loop()` reads `brightness2` to get delay from array
6. Triac fires at that delay
7. Fan runs at corresponding speed

The triac doesn't know the slider - the ESP32 is the "translator" between web values (0-100) and hardware timing (0-7 brightness levels with specific microsecond delays).
