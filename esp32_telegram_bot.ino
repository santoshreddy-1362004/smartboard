#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>

// ===== WiFi CREDENTIALS =====
const char* ssid = "YOUR_WIFI_NAME";        
const char* password = "YOUR_WIFI_PASSWORD"; 

// ===== TELEGRAM BOT =====
#define BOT_TOKEN "XXXXXXXXXX:XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX"  // Get from @BotFather
WiFiClientSecure secured_client;
UniversalTelegramBot bot(BOT_TOKEN, secured_client);

unsigned long lastTimeBotRan;
const unsigned long BOT_DELAY = 1000; // Check messages every 1 second

// ===== PIN DEFINITIONS =====
#define RELAY_K1     14   // Light - Active LOW
#define RELAY_K2     25   // Fan - Active LOW
#define ZVC2_PIN     27   // Zero-cross detector
#define TRIAC2_PIN   26   // Triac control

// ===== VARIABLES =====
volatile bool zc2 = false;
bool lightOn = false;
bool fanOn = false;
int fanSpeed = 0;        // 0-100
int brightness2 = 0;     // 0-7

// 50Hz delay table (microseconds)
int dimDelay[8] = {
  8000, 7000, 6000, 5000, 4000, 3000, 1500, 500
};

// ===== INTERRUPTS =====
void IRAM_ATTR zeroCross2() { zc2 = true; }

// ===== CONTROL FUNCTIONS =====
void setLight(bool state) {
  lightOn = state;
  digitalWrite(RELAY_K1, state ? LOW : HIGH);  // Active LOW
}

void setFan(bool state) {
  fanOn = state;
  digitalWrite(RELAY_K2, state ? LOW : HIGH);  // Active LOW
  if (!state) {
    fanSpeed = 0;
    brightness2 = 0;
  }
}

void setFanSpeed(int speed) {
  speed = constrain(speed, 0, 100);
  fanSpeed = speed;
  brightness2 = map(speed, 0, 100, 0, 7);
  
  if (speed > 0) {
    setFan(true);
  } else {
    setFan(false);
  }
}

String getStatus() {
  String status = "🏠 *Smart Home Status*\n\n";
  status += "💡 Light: " + String(lightOn ? "ON ✅" : "OFF ❌") + "\n";
  status += "🌀 Fan: " + String(fanOn ? "ON ✅" : "OFF ❌") + "\n";
  status += "⚡ Fan Speed: " + String(fanSpeed) + "%\n";
  return status;
}

// ===== TELEGRAM MESSAGE HANDLER =====
void handleNewMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {
    String chat_id = bot.messages[i].chat_id;
    String text = bot.messages[i].text;
    String from_name = bot.messages[i].from_name;

    Serial.println("Message from " + from_name + ": " + text);

    // Parse commands
    if (text == "/start") {
      String welcome = "👋 Welcome to Smart Home Control!\n\n";
      welcome += "Available commands:\n";
      welcome += "/lighton - Turn light ON\n";
      welcome += "/lightoff - Turn light OFF\n";
      welcome += "/fanon - Turn fan ON\n";
      welcome += "/fanoff - Turn fan OFF\n";
      welcome += "/speed25 - Set fan to 25%\n";
      welcome += "/speed50 - Set fan to 50%\n";
      welcome += "/speed75 - Set fan to 75%\n";
      welcome += "/speed100 - Set fan to 100%\n";
      welcome += "/status - Get current status\n\n";
      welcome += "Or send: SPEED:XX (e.g., SPEED:65)";
      bot.sendMessage(chat_id, welcome, "Markdown");
    }
    else if (text == "/lighton") {
      setLight(true);
      bot.sendMessage(chat_id, "💡 Light turned ON ✅");
    }
    else if (text == "/lightoff") {
      setLight(false);
      bot.sendMessage(chat_id, "💡 Light turned OFF ❌");
    }
    else if (text == "/fanon") {
      setFan(true);
      bot.sendMessage(chat_id, "🌀 Fan turned ON ✅");
    }
    else if (text == "/fanoff") {
      setFan(false);
      bot.sendMessage(chat_id, "🌀 Fan turned OFF ❌");
    }
    else if (text == "/speed25") {
      setFanSpeed(25);
      bot.sendMessage(chat_id, "⚡ Fan speed set to 25%");
    }
    else if (text == "/speed50") {
      setFanSpeed(50);
      bot.sendMessage(chat_id, "⚡ Fan speed set to 50%");
    }
    else if (text == "/speed75") {
      setFanSpeed(75);
      bot.sendMessage(chat_id, "⚡ Fan speed set to 75%");
    }
    else if (text == "/speed100") {
      setFanSpeed(100);
      bot.sendMessage(chat_id, "⚡ Fan speed set to 100%");
    }
    else if (text == "/status") {
      bot.sendMessage(chat_id, getStatus(), "Markdown");
    }
    // Handle SPEED:XX format (for web interface)
    else if (text.startsWith("SPEED:")) {
      int speed = text.substring(6).toInt();
      setFanSpeed(speed);
      bot.sendMessage(chat_id, "⚡ Fan speed set to " + String(speed) + "%");
    }
    // Handle LIGHT:ON/OFF format (for web interface)
    else if (text == "LIGHT:ON") {
      setLight(true);
      bot.sendMessage(chat_id, "💡 Light turned ON ✅");
    }
    else if (text == "LIGHT:OFF") {
      setLight(false);
      bot.sendMessage(chat_id, "💡 Light turned OFF ❌");
    }
    // Handle FAN:ON/OFF format (for web interface)
    else if (text == "FAN:ON") {
      setFan(true);
      bot.sendMessage(chat_id, "🌀 Fan turned ON ✅");
    }
    else if (text == "FAN:OFF") {
      setFan(false);
      bot.sendMessage(chat_id, "🌀 Fan turned OFF ❌");
    }
    else {
      bot.sendMessage(chat_id, "❓ Unknown command. Send /start for help.");
    }
  }
}

void setup() {
  // Pin setup
  pinMode(RELAY_K1, OUTPUT);
  pinMode(RELAY_K2, OUTPUT);
  pinMode(ZVC2_PIN, INPUT);
  pinMode(TRIAC2_PIN, OUTPUT);

  // Safe boot
  digitalWrite(RELAY_K1, HIGH);
  digitalWrite(RELAY_K2, HIGH);
  digitalWrite(TRIAC2_PIN, LOW);

  attachInterrupt(digitalPinToInterrupt(ZVC2_PIN), zeroCross2, RISING);

  Serial.begin(115200);
  Serial.println("\n🤖 ESP32 Telegram Bot Starting...");

  // Connect to WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\n✓ WiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // Configure SSL client for Telegram
  secured_client.setCACert(TELEGRAM_CERTIFICATE_ROOT);

  Serial.println("✓ Telegram Bot Ready!");
  Serial.println("Send /start to your bot to begin");
}

void loop() {
  // Check for Telegram messages
  if (millis() - lastTimeBotRan > BOT_DELAY) {
    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    while (numNewMessages) {
      handleNewMessages(numNewMessages);
      numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    }
    lastTimeBotRan = millis();
  }

  // ===== TRIAC FIRING for FAN =====
  if (zc2 && fanOn) {
    zc2 = false;
    delayMicroseconds(dimDelay[brightness2]);
    digitalWrite(TRIAC2_PIN, HIGH);
    delayMicroseconds(15);
    digitalWrite(TRIAC2_PIN, LOW);
  }
}
