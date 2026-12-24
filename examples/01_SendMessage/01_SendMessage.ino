// AViShaTelegram - Example 01: Send a message only
// This example does not poll incoming messages.

#include <WiFi.h>
#include <AViShaTelegram.h>

const char *WIFI_SSID = "NAMA_WIFI";
const char *WIFI_PASS = "PASSWORD_WIFI";
const char *BOT_TOKEN = "TOKEN_BOTFATHER";
const char *CHAT_ID = "CHAT_ID_TELEGRAM";

AViShaTelegram bot;

void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) delay(300);

  bot.setBotToken(BOT_TOKEN);
  bot.setDefaultChatId(CHAT_ID);
  bot.setTimeout(15000);
  bot.setInsecureTLS(true); // Testing only. Use setCACert() in production.

  if (!bot.begin()) {
    Serial.println(bot.getLastError());
    return;
  }

  if (bot.sendMessage("ESP32 berhasil terhubung ke Telegram.")) {
    Serial.println("Message sent.");
  } else {
    Serial.println(bot.getLastError());
    Serial.println(bot.getRawResponse());
  }
}

void loop() {}
