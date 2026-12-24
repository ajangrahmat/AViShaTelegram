// AViShaTelegram - Example 07: Background polling with FreeRTOS
// Telegram polling runs in its own task. The Arduino loop() remains available
// for sensors, GPIO, displays, and other application logic.
//
// IMPORTANT:
// - Do not call bot methods from loop() while the Telegram task is running.
//   Keep all bot operations inside telegramTask()/handleTelegramMessage().
// - This is background polling, not non-blocking HTTP. getUpdates() still
//   waits inside its own task, without blocking the main loop.

#include <WiFi.h>
#include <AViShaTelegram.h>

const char *WIFI_SSID = "NAMA_WIFI";
const char *WIFI_PASS = "PASSWORD_WIFI";
const char *BOT_TOKEN = "TOKEN_BOTFATHER";
const char *ALLOWED_CHAT_ID = "123456789"; // Replace with your Chat ID.

AViShaTelegram bot;

const uint32_t TELEGRAM_POLL_INTERVAL_MS = 1000;

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected.");
}

void handleTelegramMessage(const AViShaTelegramMessage &message) {
  Serial.print("Telegram message: ");
  Serial.println(message.text);

  if (message.command == "start") {
    bot.sendMessageTo(message.chatId,
      "ESP32 Telegram bot aktif.\nKirim /help untuk melihat perintah.");
  }
  else if (message.command == "help") {
    bot.sendMessageTo(message.chatId,
      "/start - Mulai bot\n"
      "/status - Status ESP32\n"
      "/help - Bantuan");
  }
  else if (message.command == "status") {
    String reply = "ESP32 online\n";
    reply += "WiFi RSSI: " + String(WiFi.RSSI()) + " dBm";
    bot.sendMessageTo(message.chatId, reply);
  }
  else {
    bot.sendMessageTo(message.chatId,
      "Perintah tidak dikenal. Kirim /help.");
  }
}

void telegramTask(void *parameter) {
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) {
      vTaskDelay(pdMS_TO_TICKS(1000));
      continue;
    }

    if (bot.getUpdates(0)) {
      for (uint8_t i = 0; i < bot.getMessageCount(); i++) {
        AViShaTelegramMessage message;
        if (!bot.getMessage(i, message)) continue;

        handleTelegramMessage(message);
      }
    } else {
      Serial.print("Telegram polling error: ");
      Serial.println(bot.getLastError());
    }

    vTaskDelay(pdMS_TO_TICKS(TELEGRAM_POLL_INTERVAL_MS));
  }
}

void setup() {
  Serial.begin(115200);
  connectWiFi();

  bot.setBotToken(BOT_TOKEN);
  bot.setAllowedChatId(ALLOWED_CHAT_ID);
  bot.setTimeout(15000);
  bot.setUpdateLimit(10);
  bot.setInsecureTLS(true); // Testing only. Use setCACert() in production.

  if (!bot.begin()) {
    Serial.print("Telegram initialization failed: ");
    Serial.println(bot.getLastError());
    return;
  }

  // Start Telegram polling in a separate FreeRTOS task.
  BaseType_t taskCreated = xTaskCreate(
    telegramTask,
    "TelegramTask",
    8192,
    nullptr,
    1,
    nullptr
  );

  if (taskCreated != pdPASS) {
    Serial.println("Failed to create Telegram task.");
  } else {
    Serial.println("Telegram background polling started.");
  }
}

void loop() {
  // Main application keeps running while Telegram polling is handled
  // by telegramTask().
  //
  // Example: read a sensor or control an output here.
  // Do not call bot methods here while telegramTask() is active.

  delay(10);
}
