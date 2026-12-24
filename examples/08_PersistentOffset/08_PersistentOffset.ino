// AViShaTelegram - Example 08: Persistent polling offset with Preferences
// Save the offset only after processing the whole batch, so the next boot
// does not skip messages that were received but not yet handled.

#include <WiFi.h>
#include <Preferences.h>
#include <AViShaTelegram.h>

const char *WIFI_SSID = "NAMA_WIFI";
const char *WIFI_PASS = "PASSWORD_WIFI";
const char *BOT_TOKEN = "TOKEN_BOTFATHER";
const char *CHAT_ID = "CHAT_ID_TELEGRAM";

AViShaTelegram bot;
Preferences preferences;

const unsigned long POLL_INTERVAL_MS = 1000;
unsigned long lastPoll = 0;
int64_t persistedOffset = 0;
bool preferencesReady = false;

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) delay(300);
}

void setup() {
  Serial.begin(115200);
  connectWiFi();

  preferencesReady = preferences.begin("avisha-tg", false);
  const int64_t savedOffset = preferencesReady ? preferences.getLong64("offset", 0) : 0;
  persistedOffset = savedOffset;
  if (!preferencesReady) {
    Serial.println("Preferences init failed; offset will not persist.");
  }

  bot.setBotToken(BOT_TOKEN);
  bot.setDefaultChatId(CHAT_ID);
  bot.setAllowedChatId(CHAT_ID);
  bot.setWiFiAutoReconnect(true);
  bot.setMaxRetries(2);
  bot.setRetryDelay(500);
  bot.setOffset(savedOffset);
  bot.setInsecureTLS(true); // Testing only. Use setCACert() in production.

  if (!bot.begin()) {
    Serial.println(bot.getLastError());
    return;
  }

  if (!bot.validateToken()) {
    Serial.println(bot.getLastError());
    return;
  }

  bot.sendMessage("ESP32 online. Offset dipulihkan dari NVS.");
}

void loop() {
  if (millis() - lastPoll < POLL_INTERVAL_MS) return;
  lastPoll = millis();

  if (!bot.isWiFiConnected()) {
    Serial.println("WiFi disconnected; waiting for reconnect.");
    return;
  }

  if (!bot.getUpdates(0)) {
    Serial.println(bot.getLastError());
    return;
  }

  bool batchHandled = true;

  for (uint8_t i = 0; i < bot.getMessageCount(); i++) {
    AViShaTelegramMessage message;
    if (!bot.getMessage(i, message)) continue;

    if (message.command == "status") {
      String reply = "ESP32 online\n";
      reply += "IP: " + WiFi.localIP().toString() + "\n";
      reply += "RSSI: " + String(WiFi.RSSI()) + " dBm";
      if (!bot.sendMessageTo(message.chatId, reply)) batchHandled = false;
    }
    else if (message.command == "help") {
      if (!bot.sendMessageTo(message.chatId, "/status - Status ESP32\n/help - Bantuan")) {
        batchHandled = false;
      }
    }
  }

  // If a reply failed, rewind to the last persisted offset and retry the
  // batch later. This is at-least-once processing, so replies may repeat if
  // a previous message in the same batch was already delivered.
  if (!batchHandled) {
    bot.setOffset(persistedOffset);
    lastPoll = 0;
    return;
  }

  const int64_t currentOffset = bot.getOffset();
  if (preferencesReady && currentOffset != persistedOffset) {
    if (preferences.putLong64("offset", currentOffset) == sizeof(int64_t)) {
      persistedOffset = currentOffset;
    } else {
      Serial.println("Failed to save Telegram offset to NVS.");
    }
  }
}
