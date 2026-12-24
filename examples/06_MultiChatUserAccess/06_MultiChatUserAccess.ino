// AViShaTelegram - Example 06: Multiple chats and users
// A message passes only when its chat AND sender are in their allowlists.
// IDs inside each allowlist are alternatives (OR).

#include <WiFi.h>
#include <AViShaTelegram.h>

const char *WIFI_SSID = "NAMA_WIFI";
const char *WIFI_PASS = "PASSWORD_WIFI";
const char *BOT_TOKEN = "TOKEN_BOTFATHER";

// Replace these sample IDs with your real Telegram Chat IDs.
const char *ALLOWED_CHAT_IDS[] = {
  "-1001234567890", // Group 1
  "-1009876543210", // Group 2
  "123456789"       // Private chat
};

// Replace these sample IDs with your real Telegram User IDs.
const char *ALLOWED_USER_IDS[] = {
  "111111111",
  "222222222",
  "333333333"
};

AViShaTelegram bot;
const unsigned long POLL_INTERVAL = 1000;
unsigned long lastPoll = 0;

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
  }
}

void setup() {
  Serial.begin(115200);
  connectWiFi();

  bot.setBotToken(BOT_TOKEN);
  bot.setTimeout(15000);
  bot.setUpdateLimit(10);
  bot.setInsecureTLS(true); // Testing only. Use setCACert() in production.

  for (const char *chatId : ALLOWED_CHAT_IDS) {
    if (!bot.addAllowedChatId(chatId)) {
      Serial.println("Gagal menambahkan Chat ID.");
    }
  }

  for (const char *userId : ALLOWED_USER_IDS) {
    if (!bot.addAllowedUserId(userId)) {
      Serial.println("Gagal menambahkan User ID.");
    }
  }

  // To allow every sender in the configured chats, do not add user IDs.
  // An empty user allowlist means no sender filter.

  if (!bot.begin()) {
    Serial.println(bot.getLastError());
    return;
  }

  Serial.print("Allowed chats: ");
  Serial.println(bot.getAllowedChatCount());
  Serial.print("Allowed users: ");
  Serial.println(bot.getAllowedUserCount());
}

void loop() {
  if (millis() - lastPoll < POLL_INTERVAL) return;
  lastPoll = millis();

  if (!bot.getUpdates()) {
    Serial.println(bot.getLastError());
    return;
  }

  for (uint8_t i = 0; i < bot.getMessageCount(); i++) {
    AViShaTelegramMessage message;
    if (!bot.getMessage(i, message)) continue;

    Serial.print("Chat type: ");
    Serial.println(message.chatType);
    Serial.print("Chat ID: ");
    Serial.println(message.chatId);
    Serial.print("User ID: ");
    Serial.println(message.userId);
    Serial.print("Text: ");
    Serial.println(message.text);

    if (message.command == "start") {
      bot.sendMessageTo(message.chatId,
        "Bot aktif. Kamu termasuk dalam daftar akses.");
    }
    else if (message.command == "status") {
      String status = "ESP32 online\n";
      status += "Chat type: " + message.chatType + "\n";
      status += "WiFi RSSI: " + String(WiFi.RSSI()) + " dBm";
      bot.sendMessageTo(message.chatId, status);
    }
    else if (message.command == "help") {
      bot.sendMessageTo(message.chatId,
        "/start - Mulai bot\n"
        "/status - Status ESP32\n"
        "/help - Bantuan");
    }
  }
}
