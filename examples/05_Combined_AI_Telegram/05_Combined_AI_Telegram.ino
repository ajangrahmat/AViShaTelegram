// Combined example: AViShaAI + AViShaTelegram
// Install both libraries first.
// The sketch owns polling, commands, prompt, JSON body, and reply formatting.

#include <WiFi.h>
#include <AViShaAI.h>
#include <AViShaTelegram.h>
#include <string.h>

const char *WIFI_SSID = "NAMA_WIFI";
const char *WIFI_PASS = "PASSWORD_WIFI";
const char *BOT_TOKEN = "TOKEN_BOTFATHER";
const char *CHAT_ID = "CHAT_ID_TELEGRAM";
const char *AI_ENDPOINT = "https://alamat-api-avisha";
const char *AI_API_KEY = "API_KEY_AVISHA";
const char *AI_MODEL = "deepseek-v4-flash";

const unsigned long POLL_INTERVAL = 1000;
unsigned long lastPoll = 0;

AViShaAI ai;
AViShaTelegram bot;

String escapeJSON(const String &input) {
  String output;
  output.reserve(input.length() + 16);
  const char hex[] = "0123456789ABCDEF";

  for (size_t i = 0; i < input.length(); i++) {
    uint8_t c = (uint8_t)input[i];
    switch (c) {
      case '"': output += "\\\""; break;
      case '\\': output += "\\\\"; break;
      case '\b': output += "\\b"; break;
      case '\f': output += "\\f"; break;
      case '\n': output += "\\n"; break;
      case '\r': output += "\\r"; break;
      case '\t': output += "\\t"; break;
      default:
        if (c < 0x20) {
          output += "\\u00";
          output += hex[(c >> 4) & 0x0F];
          output += hex[c & 0x0F];
        } else {
          output += (char)c;
        }
        break;
    }
  }
  return output;
}

String escapeHTMLLimited(const String &input, size_t maxBytes, bool &truncated) {
  String output;
  output.reserve(maxBytes);
  truncated = false;

  for (size_t i = 0; i < input.length();) {
    const unsigned char c = (unsigned char)input[i];
    const char *escaped = nullptr;

    if (c == '&') escaped = "&amp;";
    else if (c == '<') escaped = "&lt;";
    else if (c == '>') escaped = "&gt;";

    if (escaped) {
      const size_t n = strlen(escaped);
      if (output.length() + n > maxBytes) {
        truncated = true;
        break;
      }
      output += escaped;
      i++;
      continue;
    }

    size_t charLength = 1;
    if ((c & 0xE0) == 0xC0) charLength = 2;
    else if ((c & 0xF0) == 0xE0) charLength = 3;
    else if ((c & 0xF8) == 0xF0) charLength = 4;

    if (i + charLength > input.length() ||
        output.length() + charLength > maxBytes) {
      truncated = true;
      break;
    }

    for (size_t j = 0; j < charLength; j++) output += input[i + j];
    i += charLength;
  }

  return output;
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println(" connected.");
}

void configureAI() {
  ai.setEndpoint(AI_ENDPOINT);
  ai.setApiKey(AI_API_KEY);
  ai.setModel(AI_MODEL);
  ai.setTimeout(30000);
  ai.setInsecureTLS(true); // Testing only. Use ai.setCACert() in production.

  if (!ai.begin()) {
    Serial.print("AI configuration error: ");
    Serial.println(ai.getError());
  }
}

void configureTelegram() {
  bot.setBotToken(BOT_TOKEN);
  bot.setDefaultChatId(CHAT_ID);
  bot.setAllowedChatId(CHAT_ID);
  bot.setTimeout(15000);
  bot.setUpdateLimit(5);
  bot.setInsecureTLS(true); // Testing only. Use bot.setCACert() in production.

  if (!bot.begin()) {
    Serial.print("Telegram configuration error: ");
    Serial.println(bot.getLastError());
    return;
  }

  bot.sendMessage("✅ ESP32 AI + Telegram siap. Ketik /help.");

  // The sketch creates its own Telegram command menu.
  String commands =
    "{\"commands\":["
    "{\"command\":\"start\",\"description\":\"Mulai bot\"},"
    "{\"command\":\"help\",\"description\":\"Bantuan\"},"
    "{\"command\":\"test\",\"description\":\"Tes AI\"},"
    "{\"command\":\"ask\",\"description\":\"Tanya AI\"},"
    "{\"command\":\"status\",\"description\":\"Status ESP32\"}"
    "]}";

  String response;
  if (!bot.request("setMyCommands", commands, response)) {
    Serial.println(bot.getLastError());
    Serial.println(response);
  }
}

void askAI(const String &chatId, const String &prompt) {
  if (prompt.length() == 0) {
    bot.sendMessageTo(chatId, "Prompt tidak boleh kosong.");
    return;
  }

  bot.sendMessageTo(chatId,
    "⏳ Tunggu ya, AViSha AI sedang memproses permintaanmu...");

  // Request JSON is controlled entirely by this sketch.
  String body =
    "{\"model\":\"" + String(AI_MODEL) + "\","
    "\"messages\":["
    "{\"role\":\"user\",\"content\":\""
    + escapeJSON(prompt) + "\"}"
    "]}";

  const bool success = ai.sendRequest(body);

  String report;
  if (success) {
    bool truncated = false;
    if (ai.getContent().length() > 0) {
      report = escapeHTMLLimited(ai.getContent(), 3300, truncated);
    } else {
      // Some APIs return a different schema. Preserve raw response for inspection.
      report = escapeHTMLLimited(ai.getRawResponse(), 3300, truncated);
    }
    if (truncated) report += "\n\n[Respons dipotong agar muat di Telegram]";
  } else {
    bool truncated = false;
    report = "❌ AI request gagal: " +
      escapeHTMLLimited(ai.getError(), 3300, truncated);
  }

  report += "\n\n<b>HTTP:</b> " + String(ai.getHTTPCode());
  report += "\n<b>Latency:</b> " + String(ai.getResponseTime()) + " ms";

  bot.sendMessageTo(chatId, report, "HTML");
}

void handleMessage(const AViShaTelegramMessage &message) {
  if (!message.isCommand()) return;

  if (message.command == "start") {
    bot.sendMessageTo(message.chatId,
      "Halo! ESP32 siap. Ketik /help untuk daftar perintah.");
  }
  else if (message.command == "help") {
    bot.sendMessageTo(message.chatId,
      "/start - Mulai bot\n"
      "/help - Bantuan\n"
      "/test - Tes prompt bawaan\n"
      "/ask pertanyaan - Tanya AI\n"
      "/status - Status ESP32");
  }
  else if (message.command == "test") {
    askAI(message.chatId,
      "Halo dari ESP32, analisa suhu ruang dong!");
  }
  else if (message.command == "ask") {
    askAI(message.chatId, message.args);
  }
  else if (message.command == "status") {
    String status = "WiFi: Connected\n";
    status += "SSID: " + WiFi.SSID() + "\n";
    status += "IP: " + WiFi.localIP().toString() + "\n";
    status += "RSSI: " + String(WiFi.RSSI()) + " dBm\n";
    status += "Model: " + String(AI_MODEL);
    bot.sendMessageTo(message.chatId, status);
  }
  else {
    bot.sendMessageTo(message.chatId, "Command tidak dikenal. Ketik /help.");
  }
}

void setup() {
  Serial.begin(115200);
  connectWiFi();
  configureAI();
  configureTelegram();
}

void loop() {
  // Polling is deliberately controlled by the sketch.
  if (millis() - lastPoll < POLL_INTERVAL) return;
  lastPoll = millis();

  if (!bot.getUpdates()) {
    Serial.println(bot.getLastError());
    return;
  }

  for (uint8_t i = 0; i < bot.getMessageCount(); i++) {
    AViShaTelegramMessage message;
    if (bot.getMessage(i, message)) {
      handleMessage(message);
    }
  }
}
