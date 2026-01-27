#include <WiFi.h>
#include <WebServer.h>

// ===== ACCESS POINT CREDENTIALS =====
// The ESP32 will create its own WiFi network.
const char* apSsid = "ESP32-SmartHome";   // Network name you will see on phone
const char* apPass = "12345678";          // Min 8 chars; change if you like

WebServer server(80);

// ===== PIN DEFINITIONS =====
// Channel 1 - LIGHT (Relay only)
#define RELAY_K1     14   // Active LOW

// Channel 2 - FAN (Relay + Triac dimmer)
#define ZVC2_PIN     27
#define TRIAC2_PIN   26
#define RELAY_K2     25   // Active LOW

// ===== VARIABLES =====
volatile bool zc2 = false;

bool lightOn = false;    // K1 - Light state
bool fanOn = false;      // K2 - Fan state
int fanSpeed = 0;        // 0-100 from web slider
int brightness2 = 0;     // 0-7 for triac

// 50Hz delay table (microseconds)
int dimDelay[8] = {
  8000,  // 0 = OFF (almost)
  7000,
  6000,
  5000,
  4000,
  3000,
  1500,
  500    // 7 = FULL
};

// ===== INTERRUPTS =====
void IRAM_ATTR zeroCross2() { zc2 = true; }

// ===== WEB SERVER HANDLERS =====

// Serve the HTML page
void handleRoot() {
  String html = R"=====(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Smart Home Control</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body {
      font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
      background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
      min-height: 100vh;
      padding: 20px;
    }
    .container {
      max-width: 500px;
      margin: 0 auto;
      background: white;
      border-radius: 20px;
      box-shadow: 0 20px 60px rgba(0,0,0,0.3);
      padding: 30px;
    }
    h1 {
      text-align: center;
      color: #333;
      margin-bottom: 30px;
      font-size: 28px;
    }
    .control-card {
      background: #f8f9fa;
      border-radius: 15px;
      padding: 25px;
      margin-bottom: 20px;
      box-shadow: 0 4px 6px rgba(0,0,0,0.1);
    }
    .card-header {
      display: flex;
      justify-content: space-between;
      align-items: center;
      margin-bottom: 15px;
    }
    .card-title {
      font-size: 20px;
      font-weight: 600;
      color: #333;
    }
    .switch {
      position: relative;
      display: inline-block;
      width: 60px;
      height: 34px;
    }
    .switch input {
      opacity: 0;
      width: 0;
      height: 0;
    }
    .slider {
      position: absolute;
      cursor: pointer;
      top: 0;
      left: 0;
      right: 0;
      bottom: 0;
      background-color: #ccc;
      transition: 0.4s;
      border-radius: 34px;
    }
    .slider:before {
      position: absolute;
      content: "";
      height: 26px;
      width: 26px;
      left: 4px;
      bottom: 4px;
      background-color: white;
      transition: 0.4s;
      border-radius: 50%;
    }
    input:checked + .slider {
      background-color: #4CAF50;
    }
    input:checked + .slider:before {
      transform: translateX(26px);
    }
    .speed-control {
      margin-top: 20px;
    }
    .speed-label {
      display: flex;
      justify-content: space-between;
      margin-bottom: 10px;
      color: #666;
      font-size: 14px;
    }
    .speed-value {
      font-weight: bold;
      color: #667eea;
      font-size: 18px;
    }
    .speed-slider {
      width: 100%;
      height: 8px;
      border-radius: 5px;
      background: #ddd;
      outline: none;
      -webkit-appearance: none;
    }
    .speed-slider::-webkit-slider-thumb {
      -webkit-appearance: none;
      appearance: none;
      width: 25px;
      height: 25px;
      border-radius: 50%;
      background: #667eea;
      cursor: pointer;
      box-shadow: 0 2px 5px rgba(0,0,0,0.2);
    }
    .speed-slider::-moz-range-thumb {
      width: 25px;
      height: 25px;
      border-radius: 50%;
      background: #667eea;
      cursor: pointer;
      border: none;
      box-shadow: 0 2px 5px rgba(0,0,0,0.2);
    }
    .status {
      text-align: center;
      margin-top: 20px;
      padding: 10px;
      border-radius: 10px;
      background: #e3f2fd;
      color: #1976d2;
      font-size: 14px;
    }
    .icon {
      font-size: 24px;
      margin-right: 10px;
    }
  </style>
</head>
<body>
  <div class="container">
    <h1>🏠 Smart Home Control</h1>
    
    <!-- LIGHT CONTROL -->
    <div class="control-card">
      <div class="card-header">
        <span class="card-title"><span class="icon">💡</span>Light</span>
        <label class="switch">
          <input type="checkbox" id="lightSwitch" onchange="toggleLight()">
          <span class="slider"></span>
        </label>
      </div>
    </div>

    <!-- FAN CONTROL -->
    <div class="control-card">
      <div class="card-header">
        <span class="card-title"><span class="icon">🌀</span>Fan</span>
        <label class="switch">
          <input type="checkbox" id="fanSwitch" onchange="toggleFan()">
          <span class="slider"></span>
        </label>
      </div>
      
      <div class="speed-control">
        <div class="speed-label">
          <span>Speed</span>
          <span class="speed-value" id="speedValue">0%</span>
        </div>
        <input type="range" min="0" max="100" value="0" 
               class="speed-slider" id="speedSlider" 
               oninput="updateSpeed(this.value)">
      </div>
    </div>

    <div class="status" id="status">Ready</div>
  </div>

  <script>
    // Get current ESP32 IP automatically
    const espIP = window.location.hostname;

    function toggleLight() {
      const isOn = document.getElementById('lightSwitch').checked;
      const cmd = isOn ? 'on' : 'off';
      
      fetch(`http://${espIP}/light?state=${cmd}`)
        .then(response => response.text())
        .then(data => {
          document.getElementById('status').textContent = 
            `💡 Light turned ${isOn ? 'ON' : 'OFF'}`;
        })
        .catch(err => {
          document.getElementById('status').textContent = '❌ Connection failed';
        });
    }

    function toggleFan() {
      const isOn = document.getElementById('fanSwitch').checked;
      const cmd = isOn ? 'on' : 'off';
      
      fetch(`http://${espIP}/fan?state=${cmd}`)
        .then(response => response.text())
        .then(data => {
          document.getElementById('status').textContent = 
            `🌀 Fan turned ${isOn ? 'ON' : 'OFF'}`;
          
          // If turning off, reset slider
          if (!isOn) {
            document.getElementById('speedSlider').value = 0;
            document.getElementById('speedValue').textContent = '0%';
          }
        })
        .catch(err => {
          document.getElementById('status').textContent = '❌ Connection failed';
        });
    }

    function updateSpeed(value) {
      document.getElementById('speedValue').textContent = value + '%';
      
      // Auto-turn on fan if slider moved
      if (value > 0) {
        document.getElementById('fanSwitch').checked = true;
      }
      
      fetch(`http://${espIP}/fan?speed=${value}`)
        .then(response => response.text())
        .then(data => {
          document.getElementById('status').textContent = 
            `🌀 Fan speed set to ${value}%`;
        })
        .catch(err => {
          document.getElementById('status').textContent = '❌ Connection failed';
        });
    }
  </script>
</body>
</html>
)=====";
  
  server.send(200, "text/html", html);
}

// Handle light control
void handleLight() {
  if (server.hasArg("state")) {
    String state = server.arg("state");
    
    if (state == "on") {
      digitalWrite(RELAY_K1, LOW);  // Active LOW
      lightOn = true;
      server.send(200, "text/plain", "Light ON");
    } 
    else if (state == "off") {
      digitalWrite(RELAY_K1, HIGH);
      lightOn = false;
      server.send(200, "text/plain", "Light OFF");
    }
  } else {
    server.send(400, "text/plain", "Missing state parameter");
  }
}

// Handle fan control
void handleFan() {
  // Handle ON/OFF
  if (server.hasArg("state")) {
    String state = server.arg("state");
    
    if (state == "on") {
      digitalWrite(RELAY_K2, LOW);  // Active LOW
      fanOn = true;
      server.send(200, "text/plain", "Fan ON");
    } 
    else if (state == "off") {
      digitalWrite(RELAY_K2, HIGH);
      fanOn = false;
      fanSpeed = 0;
      brightness2 = 0;
      server.send(200, "text/plain", "Fan OFF");
    }
  }
  // Handle SPEED
  else if (server.hasArg("speed")) {
    int speed = server.arg("speed").toInt();
    speed = constrain(speed, 0, 100);
    fanSpeed = speed;
    
    // Map 0-100 to 0-7 for triac dimming
    brightness2 = map(speed, 0, 100, 0, 7);
    
    // Auto-turn on fan if speed > 0
    if (speed > 0) {
      digitalWrite(RELAY_K2, LOW);
      fanOn = true;
    } else {
      digitalWrite(RELAY_K2, HIGH);
      fanOn = false;
    }
    
    server.send(200, "text/plain", "Speed set to " + String(speed) + "%");
  }
  else {
    server.send(400, "text/plain", "Missing parameter");
  }
}

// Get current status (optional - for app to sync)
void handleStatus() {
  String json = "{";
  json += "\"light\":" + String(lightOn ? "true" : "false") + ",";
  json += "\"fan\":" + String(fanOn ? "true" : "false") + ",";
  json += "\"speed\":" + String(fanSpeed);
  json += "}";
  
  server.send(200, "application/json", json);
}

void setup() {
  // Pin setup
  pinMode(RELAY_K1, OUTPUT);
  pinMode(ZVC2_PIN, INPUT);
  pinMode(TRIAC2_PIN, OUTPUT);
  pinMode(RELAY_K2, OUTPUT);

  // Safe boot
  digitalWrite(RELAY_K1, HIGH);
  digitalWrite(RELAY_K2, HIGH);
  digitalWrite(TRIAC2_PIN, LOW);

  attachInterrupt(digitalPinToInterrupt(ZVC2_PIN), zeroCross2, RISING);

  Serial.begin(115200);
  Serial.println("\nESP32 WiFi Dimmer Starting...");

  // Start WiFi Access Point
  Serial.println("Starting Access Point...");
  bool apOk = WiFi.softAP(apSsid, apPass);
  if (!apOk) {
    Serial.println("Failed to start AP. Rebooting...");
    delay(2000);
    ESP.restart();
  }

  // Optional: set a static AP IP (default 192.168.4.1)
  IPAddress apIP(192, 168, 4, 1);
  IPAddress gateway(192, 168, 4, 1);
  IPAddress subnet(255, 255, 255, 0);
  WiFi.softAPConfig(apIP, gateway, subnet);

  Serial.println("\n✓ Access Point Started!");
  Serial.print("SSID: "); Serial.println(apSsid);
  Serial.print("Password: "); Serial.println(apPass);
  Serial.print("IP Address: "); Serial.println(WiFi.softAPIP());
  Serial.println("Connect your phone to this WiFi, then open http://" + WiFi.softAPIP().toString());

  // Setup web server routes
  server.on("/", handleRoot);
  server.on("/light", handleLight);
  server.on("/fan", handleFan);
  server.on("/status", handleStatus);

  server.begin();
  Serial.println("Web server started!");
}

void loop() {
  server.handleClient();  // Handle web requests

  // ===== TRIAC FIRING for FAN =====
  if (zc2 && fanOn) {
    zc2 = false;
    delayMicroseconds(dimDelay[brightness2]);
    digitalWrite(TRIAC2_PIN, HIGH);
    delayMicroseconds(15);
    digitalWrite(TRIAC2_PIN, LOW);
  }
}
