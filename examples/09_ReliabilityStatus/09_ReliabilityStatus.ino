// AViShaTelegram - Example 09: Reliability and connection status

#include <WiFi.h>
#include <AViShaTelegram.h>

const char *WIFI_SSID = "NAMA_WIFI";
const char *WIFI_PASS = "PASSWORD_WIFI";
const char *BOT_TOKEN = "TOKEN_BOTFATHER";
const char *CHAT_ID = "CHAT_ID_TELEGRAM";

AViShaTelegram bot;
unsigned long lastStatus = 0;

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
  bot.setWiFiAutoReconnect(true);
  bot.setMaxRetries(3);
  bot.setRetryDelay(500);
  bot.setInsecureTLS(true); // Testing only. Use setCACert() in production.

  if (!bot.begin()) {
    Serial.print("begin() failed: ");
    Serial.println(bot.getLastError());
    return;
  }

  if (!bot.validateToken()) {
    Serial.print("Token validation failed: ");
    Serial.println(bot.getLastError());
    return;
  }

  Serial.print("Connected to bot @");
  Serial.println(bot.getBotUsername());
  bot.sendMessage("ESP32 online. Reliability check enabled.");
}

void loop() {
  if (millis() - lastStatus >= 5000) {
    lastStatus = millis();
    Serial.print("WiFi connected: ");
    Serial.println(bot.isWiFiConnected() ? "yes" : "no");
    Serial.print("Library ready: ");
    Serial.println(bot.isReady() ? "yes" : "no");
    Serial.print("HTTP code: ");
    Serial.println(bot.getHTTPCode());
    Serial.print("Last retry_after: ");
    Serial.print(bot.getRetryAfter());
    Serial.println(" second(s)");
  }
  delay(10);
}
