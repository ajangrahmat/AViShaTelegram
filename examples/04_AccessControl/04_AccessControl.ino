// AViShaTelegram - Example 04: Restrict both chat and sender
// Both allowlists must match when both are configured.

#include <WiFi.h>
#include <AViShaTelegram.h>

const char *WIFI_SSID = "NAMA_WIFI";
const char *WIFI_PASS = "PASSWORD_WIFI";
const char *BOT_TOKEN = "TOKEN_BOTFATHER";
const char *GROUP_CHAT_ID = "-1001234567890";
const char *ALLOWED_USER_ID = "123456789";

AViShaTelegram bot;
unsigned long lastPoll = 0;

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) delay(300);

  bot.setBotToken(BOT_TOKEN);
  bot.setDefaultChatId(GROUP_CHAT_ID);
  bot.setAllowedChatId(GROUP_CHAT_ID);
  bot.setAllowedUserId(ALLOWED_USER_ID);
  bot.setInsecureTLS(true); // Testing only.

  if (!bot.begin()) Serial.println(bot.getLastError());
}

void loop() {
  if (millis() - lastPoll < 1000) return;
  lastPoll = millis();

  if (!bot.getUpdates()) {
    Serial.println(bot.getLastError());
    return;
  }

  for (uint8_t i = 0; i < bot.getMessageCount(); i++) {
    AViShaTelegramMessage message;
    if (!bot.getMessage(i, message)) continue;

    bot.sendMessageTo(message.chatId,
      "Pesan dari user yang diizinkan: " + message.text);
  }
}
