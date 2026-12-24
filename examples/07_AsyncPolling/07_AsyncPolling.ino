// AViShaTelegram - Example 07: Managed background polling
// The library owns the FreeRTOS task. The main loop remains available.

#include <WiFi.h>
#include <AViShaTelegram.h>

const char *WIFI_SSID = "NAMA_WIFI";
const char *WIFI_PASS = "PASSWORD_WIFI";
const char *BOT_TOKEN = "TOKEN_BOTFATHER";
const char *ALLOWED_CHAT_ID = "123456789";

AViShaTelegram bot;

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected.");
}

void onTelegramMessage(const AViShaTelegramMessage &message, void *context) {
  AViShaTelegram *telegram = static_cast<AViShaTelegram *>(context);
  Serial.print("Message: ");
  Serial.println(message.text);

  if (message.command == "start") {
    telegram->sendMessageTo(message.chatId, "ESP32 Telegram bot aktif. Kirim /help.");
  }
  else if (message.command == "help") {
    telegram->sendMessageTo(message.chatId,
      "/start - Mulai bot\n/status - Status ESP32\n/stop - Hentikan polling\n/help - Bantuan");
  }
  else if (message.command == "status") {
    String reply = "ESP32 online\n";
    reply += "WiFi RSSI: " + String(WiFi.RSSI()) + " dBm";
    telegram->sendMessageTo(message.chatId, reply);
  }
  else if (message.command == "stop") {
    telegram->sendMessageTo(message.chatId, "Background polling dihentikan.");
    telegram->stopAsyncPolling();
  }
  else {
    telegram->sendMessageTo(message.chatId, "Perintah tidak dikenal. Kirim /help.");
  }
}

void setup() {
  Serial.begin(115200);
  connectWiFi();

  bot.setBotToken(BOT_TOKEN);
  bot.setAllowedChatId(ALLOWED_CHAT_ID);
  bot.setWiFiAutoReconnect(true);
  bot.setMaxRetries(2);
  bot.setRetryDelay(500);
  bot.setInsecureTLS(true); // Testing only. Use setCACert() in production.

  if (!bot.begin()) {
    Serial.println(bot.getLastError());
    return;
  }

  if (!bot.validateToken()) {
    Serial.print("Invalid bot token: ");
    Serial.println(bot.getLastError());
    return;
  }

  Serial.print("Bot username: @");
  Serial.println(bot.getBotUsername());

  if (!bot.startAsyncPolling(onTelegramMessage, &bot, 1000, 0)) {
    Serial.print("Failed to start polling: ");
    Serial.println(bot.getLastError());
  }
}

void loop() {
  // Run sensors, actuators, displays, and other application logic here.
  // Do not call sendMessage(), getUpdates(), or request() here while the
  // background task is active. Use the callback for Telegram operations.
  delay(10);
}
