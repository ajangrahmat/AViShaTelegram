// AViShaTelegram - Example 02: Manual polling and custom commands
// The sketch controls when to poll and what each command does.

#include <WiFi.h>
#include <AViShaTelegram.h>

const char *WIFI_SSID = "NAMA_WIFI";
const char *WIFI_PASS = "PASSWORD_WIFI";
const char *BOT_TOKEN = "TOKEN_BOTFATHER";
const char *CHAT_ID = "CHAT_ID_TELEGRAM";

AViShaTelegram bot;

const unsigned long POLL_INTERVAL = 1000;
unsigned long lastPoll = 0;

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) delay(300);
}

void setup() {
  Serial.begin(115200);
  connectWiFi();

  bot.setBotToken(BOT_TOKEN);
  bot.setDefaultChatId(CHAT_ID);
  bot.setAllowedChatId(CHAT_ID); // Only this chat can issue commands.
  // Optional sender restriction, useful in a group:
  // bot.setAllowedUserId("USER_ID_TELEGRAM");
  bot.setTimeout(15000);
  bot.setUpdateLimit(5);
  bot.setInsecureTLS(true); // Testing only.

  if (!bot.begin()) {
    Serial.println(bot.getLastError());
    return;
  }

  bot.sendMessage("Telegram bot ready. Send /help.");
}

void loop() {
  // Polling cadence is fully controlled by the sketch.
  if (millis() - lastPoll < POLL_INTERVAL) return;
  lastPoll = millis();

  if (!bot.getUpdates()) {
    Serial.println(bot.getLastError());
    return;
  }

  for (uint8_t i = 0; i < bot.getMessageCount(); i++) {
    AViShaTelegramMessage message;
    if (!bot.getMessage(i, message)) continue;

    Serial.print("From: "); Serial.println(message.username);
    Serial.print("Chat ID: "); Serial.println(message.chatId);
    Serial.print("Text: "); Serial.println(message.text);
    Serial.print("Command: "); Serial.println(message.command);
    Serial.print("Args: "); Serial.println(message.args);

    if (message.command == "start") {
      bot.sendMessageTo(message.chatId, "Bot siap. Ketik /help.");
    }
    else if (message.command == "help") {
      bot.sendMessageTo(message.chatId,
        "/start - Mulai bot\n"
        "/help - Bantuan\n"
        "/status - Status ESP32\n"
        "/echo teks - Ulangi teks");
    }
    else if (message.command == "status") {
      String status = "WiFi: Connected\n";
      status += "IP: " + WiFi.localIP().toString() + "\n";
      status += "RSSI: " + String(WiFi.RSSI()) + " dBm";
      bot.sendMessageTo(message.chatId, status);
    }
    else if (message.command == "echo") {
      if (message.args.length() == 0) {
        bot.sendMessageTo(message.chatId, "Format: /echo teks");
      } else {
        bot.sendMessageTo(message.chatId, message.args);
      }
    }
    else if (message.isCommand()) {
      bot.sendMessageTo(message.chatId, "Command tidak dikenal.");
    }
  }
}
