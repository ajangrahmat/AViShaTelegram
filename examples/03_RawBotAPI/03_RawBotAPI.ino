// AViShaTelegram - Example 03: Use raw Telegram Bot API methods
// Use request() for POST JSON and requestGet() for GET methods.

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
  bot.setInsecureTLS(true); // Testing only.

  if (!bot.begin()) {
    Serial.println(bot.getLastError());
    return;
  }

  // Example GET: getMe
  String response;
  if (bot.requestGet("getMe", "", response)) {
    Serial.println("getMe response:");
    Serial.println(response);
  } else {
    Serial.println(bot.getLastError());
    Serial.println(response);
  }

  // Example POST: setMyCommands. JSON body belongs to the sketch.
  String commands =
    "{\"commands\":["
    "{\"command\":\"start\",\"description\":\"Mulai bot\"},"
    "{\"command\":\"status\",\"description\":\"Status ESP32\"},"
    "{\"command\":\"temp\",\"description\":\"Baca suhu\"}"
    "]}";

  if (!bot.request("setMyCommands", commands, response)) {
    Serial.println(bot.getLastError());
    Serial.println(response);
  }
}

void loop() {}
