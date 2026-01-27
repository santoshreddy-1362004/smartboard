# 🤖 Telegram Bot Setup Guide

## 🎯 Complete Solution Overview

```
┌─────────────────────────┐
│  Your Custom Web App    │  (GitHub Pages - with YOUR logo)
│  https://yourname.      │
│  github.io/smartboard   │
└───────────┬─────────────┘
            │
            │ HTTPS POST to api.telegram.org
            ↓
┌─────────────────────────┐
│  Telegram Bot API       │  (FREE, works worldwide)
│  api.telegram.org       │
└───────────┬─────────────┘
            │
            │ Internet
            ↓
┌─────────────────────────┐
│  ESP32 at Home          │  (Polling Telegram every 1 sec)
│  WiFi: Your Home        │
└───────────┬─────────────┘
            │
            ↓
        💡 Light
        🌀 Fan
```

**✅ No CORS issues** - Telegram API allows cross-origin
**✅ Works from anywhere** - Internet-based
**✅ Custom UI with logo** - Deploy to GitHub Pages
**✅ 100% FREE** - No paid services

---

## 📋 Step-by-Step Setup

### **Step 1: Create Telegram Bot (2 minutes)**

1. **Open Telegram app on phone**

2. **Search for: `@BotFather`**

3. **Send message:** `/newbot`

4. **Bot asks for name:** `MyHome Control` (your choice)

5. **Bot asks for username:** `myhome_control_bot` (must end with `_bot`)

6. **BotFather gives you TOKEN:**
   ```
   Your token: 1234567890:ABCdefGHIjklMNOpqrsTUVwxyz123456789
   ```
   **COPY THIS!** ⚠️

---

### **Step 2: Get Your Chat ID (1 minute)**

1. **Search for: `@userinfobot`**

2. **Send any message** (like "hi")

3. **Bot replies with your Chat ID:**
   ```
   Your Chat ID: 987654321
   ```
   **COPY THIS!** ⚠️

---

### **Step 3: Install Arduino Library (3 minutes)**

1. **Open Arduino IDE**

2. **Go to:** Tools → Manage Libraries

3. **Search:** `UniversalTelegramBot`

4. **Install:** by Brian Lough (version 1.3.0+)

5. **Search:** `ArduinoJson`

6. **Install:** by Benoit Blanchon (version 6.x)

---

### **Step 4: Upload ESP32 Code (5 minutes)**

1. **Open:** `esp32_telegram_bot.ino`

2. **Edit WiFi credentials:**
   ```cpp
   const char* ssid = "YOUR_WIFI_NAME";        
   const char* password = "YOUR_WIFI_PASSWORD";
   ```

3. **Edit Bot Token (line 8):**
   ```cpp
   #define BOT_TOKEN "1234567890:ABCdefGHIjklMNOpqrsTUVwxyz123456789"
   ```

4. **Select board:** ESP32 Dev Module

5. **Upload code**

6. **Open Serial Monitor (115200 baud)**

7. **You should see:**
   ```
   ✓ WiFi Connected!
   ✓ Telegram Bot Ready!
   Send /start to your bot to begin
   ```

---

### **Step 5: Test Bot in Telegram (1 minute)**

1. **Search for your bot:** `@myhome_control_bot`

2. **Send:** `/start`

3. **Bot replies with commands list**

4. **Send:** `/lighton`

5. **Light should turn ON!** 💡✅

**Commands available:**
```
/lighton     - Turn light ON
/lightoff    - Turn light OFF
/fanon       - Turn fan ON
/fanoff      - Turn fan OFF
/speed25     - Set fan to 25%
/speed50     - Set fan to 50%
/speed75     - Set fan to 75%
/speed100    - Set fan to 100%
/status      - Get current status
```

---

### **Step 6: Deploy Web App to GitHub Pages (5 minutes)**

1. **Go to:** https://github.com/santoshreddy-1362004/smartboard

2. **Click:** Settings → Pages

3. **Source:** Select `main` branch

4. **Save**

5. **After 2-3 minutes, your site will be live at:**
   ```
   https://santoshreddy-1362004.github.io/smartboard/webapp/
   ```

6. **Open that URL on phone**

7. **Enter:**
   - Bot Token: `1234567890:ABCdefGHIjklMNO...`
   - Chat ID: `987654321`

8. **Click:** Save & Connect

9. **Now control from anywhere!** 🎉

---

## 🎨 Customize Logo

### **Replace Placeholder with YOUR Logo:**

1. **Edit `webapp/index.html`**

2. **Find line 141:**
   ```html
   <div class="logo-placeholder">🏠</div>
   ```

3. **Replace with:**
   ```html
   <img src="logo.png" alt="My Logo">
   ```

4. **Add your `logo.png` to `webapp/` folder**

5. **Commit and push to GitHub**

6. **Done!** Your logo appears in app ✅

---

## 📱 Create Standalone MIT App (Optional)

### **For Native Mobile App Feel:**

1. **Go to:** https://appinventor.mit.edu/

2. **Create new project:** "MyHomeControl"

3. **Add components:**
   - **WebViewer1** (full screen)

4. **Blocks:**
   ```
   When Screen1.Initialize:
     Set WebViewer1.HomeUrl to 
       "https://santoshreddy-1362004.github.io/smartboard/webapp/"
   ```

5. **Build → Android App (APK)**

6. **Install on phone**

7. **Now you have standalone app!** 📱

---

## 🔒 Security Tips

### **Keep Bot Token Secret:**
- ❌ Don't share publicly
- ❌ Don't commit to public GitHub (use environment variables)
- ✅ Only share with trusted devices

### **Restrict Bot Access:**

1. **Open Telegram → Your Bot**

2. **Send:** `/setprivacy` to @BotFather

3. **Select your bot**

4. **Choose:** ENABLED (bot only sees commands)

---

## 🐛 Troubleshooting

### **ESP32 Not Connecting to Telegram:**
```
Error: SSL certificate verify failed
```
**Fix:** Update Arduino ESP32 core to latest version (2.0.0+)

---

### **Bot Not Responding:**
```
Error: Bot token is invalid
```
**Fix:** Check bot token is correct, no extra spaces

---

### **Web App Says "Connection Error":**
- Check bot token and chat ID are correct
- Check you clicked "Save & Connect"
- Check bot token has no spaces before/after

---

### **Commands Work in Telegram but Not in Web App:**
- ESP32 must be powered on
- ESP32 must be connected to WiFi
- Check Serial Monitor for errors

---

## 🚀 Advanced: Add More Features

### **Add Temperature Sensor:**

```cpp
// In ESP32 code, add:
else if (text == "/temp") {
  float temp = readTemperature();  // Your sensor code
  bot.sendMessage(chat_id, "🌡️ Temperature: " + String(temp) + "°C");
}
```

### **Add Notifications:**

```cpp
// Send alert when light turned on
void setLight(bool state) {
  lightOn = state;
  digitalWrite(RELAY_K1, state ? LOW : HIGH);
  
  if (state) {
    bot.sendMessage(YOUR_CHAT_ID, "💡 Light turned ON!");
  }
}
```

---

## ✅ Final Checklist

- [ ] Created Telegram bot via @BotFather
- [ ] Got bot token
- [ ] Got chat ID from @userinfobot
- [ ] Installed Arduino libraries
- [ ] Updated WiFi credentials in code
- [ ] Updated bot token in code
- [ ] Uploaded code to ESP32
- [ ] Tested commands in Telegram
- [ ] Deployed webpage to GitHub Pages
- [ ] Tested web interface
- [ ] Customized logo (optional)
- [ ] Created MIT App (optional)

---

## 🎉 You're Done!

**Now you can:**
- ✅ Control from **anywhere in the world**
- ✅ Use **custom web interface** with **your logo**
- ✅ Use **Telegram** directly
- ✅ Create **native mobile app** (MIT App Inventor)
- ✅ **100% FREE** - no monthly fees
- ✅ **Works forever** - no subscriptions

**Questions?** Check the code comments or Serial Monitor output!
