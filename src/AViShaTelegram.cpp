#include "AViShaTelegram.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <stdio.h>
#include <ctype.h>

static String int64ToString(int64_t value) {
  char buffer[24];
  snprintf(buffer, sizeof(buffer), "%lld", (long long)value);
  return String(buffer);
}

AViShaTelegramMessage::AViShaTelegramMessage() : updateId(0) {}

bool AViShaTelegramMessage::isCommand() const {
  return command.length() > 0;
}

bool AViShaTelegramMessage::isGroup() const {
  return chatType == "group" || chatType == "supergroup";
}

bool AViShaTelegramMessage::isPrivateChat() const {
  return chatType == "private";
}

AViShaTelegram::AViShaTelegram() {
  _rootCA = nullptr;
  _timeout = 15000;
  _httpCode = 0;
  _offset = 0;
  _insecureTLS = false;
  _started = false;
  _messageCount = 0;
  _updateLimit = MAX_MESSAGES;
  _headerCount = 0;
  _allowedChatCount = 0;
  _allowedUserCount = 0;
  _wifiAutoReconnect = true;
  _maxRetries = 2;
  _retryDelayMs = 500;
  _retryAfter = 0;
  _asyncRunning = false;
  _asyncStopRequested = false;
  _asyncTaskHandle = nullptr;
  _asyncCallback = nullptr;
  _asyncCallbackContext = nullptr;
  _asyncPollIntervalMs = 1000;
  _asyncLongPollSeconds = 0;
}

void AViShaTelegram::setBotToken(const char *token) {
  _botToken = token ? token : "";
}

void AViShaTelegram::setDefaultChatId(const char *chatId) {
  _defaultChatId = chatId ? chatId : "";
}

void AViShaTelegram::setWiFiAutoReconnect(bool enabled) {
  _wifiAutoReconnect = enabled;
  WiFi.setAutoReconnect(enabled);
}

bool AViShaTelegram::isWiFiConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

bool AViShaTelegram::isReady() const {
  return _started && isWiFiConnected();
}

void AViShaTelegram::setAllowedChatId(const char *chatId) {
  clearAllowedChats();
  if (chatId && chatId[0]) addAllowedChatId(chatId);
}

void AViShaTelegram::setAllowedUserId(const char *userId) {
  clearAllowedUsers();
  if (userId && userId[0]) addAllowedUserId(userId);
}

bool AViShaTelegram::addAllowedChatId(const char *chatId) {
  if (!chatId) return false;

  String id = chatId;
  id.trim();
  if (id.length() == 0) return false;

  for (uint8_t i = 0; i < _allowedChatCount; i++) {
    if (_allowedChatIds[i] == id) return true;
  }

  if (_allowedChatCount >= MAX_ALLOWED_IDS) return false;
  _allowedChatIds[_allowedChatCount++] = id;
  return true;
}

bool AViShaTelegram::removeAllowedChatId(const char *chatId) {
  if (!chatId) return false;

  String id = chatId;
  id.trim();

  for (uint8_t i = 0; i < _allowedChatCount; i++) {
    if (_allowedChatIds[i] != id) continue;

    for (uint8_t j = i; j + 1 < _allowedChatCount; j++) {
      _allowedChatIds[j] = _allowedChatIds[j + 1];
    }
    _allowedChatIds[--_allowedChatCount] = "";
    return true;
  }

  return false;
}

void AViShaTelegram::clearAllowedChats() {
  for (uint8_t i = 0; i < _allowedChatCount; i++) {
    _allowedChatIds[i] = "";
  }
  _allowedChatCount = 0;
}

uint8_t AViShaTelegram::getAllowedChatCount() const {
  return _allowedChatCount;
}

bool AViShaTelegram::addAllowedUserId(const char *userId) {
  if (!userId) return false;

  String id = userId;
  id.trim();
  if (id.length() == 0) return false;

  for (uint8_t i = 0; i < _allowedUserCount; i++) {
    if (_allowedUserIds[i] == id) return true;
  }

  if (_allowedUserCount >= MAX_ALLOWED_IDS) return false;
  _allowedUserIds[_allowedUserCount++] = id;
  return true;
}

bool AViShaTelegram::removeAllowedUserId(const char *userId) {
  if (!userId) return false;

  String id = userId;
  id.trim();

  for (uint8_t i = 0; i < _allowedUserCount; i++) {
    if (_allowedUserIds[i] != id) continue;

    for (uint8_t j = i; j + 1 < _allowedUserCount; j++) {
      _allowedUserIds[j] = _allowedUserIds[j + 1];
    }
    _allowedUserIds[--_allowedUserCount] = "";
    return true;
  }

  return false;
}

void AViShaTelegram::clearAllowedUsers() {
  for (uint8_t i = 0; i < _allowedUserCount; i++) {
    _allowedUserIds[i] = "";
  }
  _allowedUserCount = 0;
}

uint8_t AViShaTelegram::getAllowedUserCount() const {
  return _allowedUserCount;
}

void AViShaTelegram::setTimeout(unsigned long timeoutMs) {
  _timeout = timeoutMs;
}

void AViShaTelegram::setMaxRetries(uint8_t retries) {
  if (retries > MAX_RETRIES) retries = MAX_RETRIES;
  _maxRetries = retries;
}

void AViShaTelegram::setRetryDelay(uint16_t baseDelayMs) {
  if (baseDelayMs > 30000) baseDelayMs = 30000;
  _retryDelayMs = baseDelayMs;
}

uint8_t AViShaTelegram::getMaxRetries() const {
  return _maxRetries;
}

uint32_t AViShaTelegram::getRetryAfter() const {
  return _retryAfter;
}

void AViShaTelegram::setUpdateLimit(uint8_t limit) {
  if (limit < 1) limit = 1;
  if (limit > MAX_MESSAGES) limit = MAX_MESSAGES;
  _updateLimit = limit;
}

void AViShaTelegram::setInsecureTLS(bool enabled) {
  _insecureTLS = enabled;
  if (enabled) _rootCA = nullptr;
}

void AViShaTelegram::setCACert(const char *rootCACertificate) {
  _rootCA = rootCACertificate;
  _insecureTLS = false;
}

bool AViShaTelegram::setHeader(const char *name, const char *value) {
  if (!name || !value || !name[0]) return false;

  for (uint8_t i = 0; i < _headerCount; i++) {
    if (_headers[i].name.equalsIgnoreCase(name)) {
      _headers[i].value = value;
      return true;
    }
  }

  if (_headerCount >= MAX_HEADERS) return false;

  _headers[_headerCount].name = name;
  _headers[_headerCount].value = value;
  _headerCount++;
  return true;
}

void AViShaTelegram::clearHeaders() {
  _headerCount = 0;
}

bool AViShaTelegram::begin() {
  _lastError = "";

  if (_botToken.length() == 0) {
    _lastError = "Bot token belum diatur. Gunakan setBotToken().";
    return false;
  }

  if (WiFi.status() != WL_CONNECTED) {
    _lastError = "WiFi belum terhubung. Hubungkan WiFi sebelum begin().";
    return false;
  }

  WiFi.setAutoReconnect(_wifiAutoReconnect);
  _started = true;
  return true;
}

bool AViShaTelegram::validateToken() {
  _botUsername = "";
  String response;

  if (!requestGet("getMe", "", response)) return false;

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, response);
  if (error) {
    _lastError = String("JSON getMe tidak valid: ") + error.c_str();
    return false;
  }

  _botUsername = doc["result"]["username"].as<String>();
  if (_botUsername.length() == 0) {
    _lastError = "Respons getMe tidak memuat username bot.";
    return false;
  }

  return true;
}

const String &AViShaTelegram::getBotUsername() const {
  return _botUsername;
}

bool AViShaTelegram::getUpdates(uint8_t longPollSeconds) {
  _messageCount = 0;
  _lastError = "";

  if (!_started) {
    _lastError = "Telegram belum dimulai. Panggil begin().";
    return false;
  }

  if (WiFi.status() != WL_CONNECTED) {
    _lastError = "WiFi tidak terhubung.";
    return false;
  }

  // Telegram Bot API long-poll timeout is 0..50 seconds.
  if (longPollSeconds > 50) longPollSeconds = 50;

  // Leave five seconds of margin for connection and response transfer.
  unsigned long pollTimeout = ((unsigned long)longPollSeconds + 5UL) * 1000UL;
  unsigned long effectiveTimeout = _timeout > pollTimeout ? _timeout : pollTimeout;

  String query = "offset=" + int64ToString(_offset);
  query += "&timeout=" + String(longPollSeconds);
  query += "&limit=" + String(_updateLimit);
  query += "&allowed_updates=%5B%22message%22%5D";

  String response;
  if (!_performRequest("getUpdates", "", query, false, response, effectiveTimeout)) {
    return false;
  }

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, response);
  if (error) {
    _lastError = String("JSON Telegram tidak valid: ") + error.c_str();
    return false;
  }

  if (!(doc["ok"] | false)) {
    _lastError = doc["description"].as<String>();
    if (_lastError.length() == 0) {
      _lastError = "Telegram API mengembalikan error.";
    }
    return false;
  }

  JsonArray updates = doc["result"].as<JsonArray>();

  for (JsonObject update : updates) {
    const int64_t updateId = update["update_id"].as<int64_t>();

    // Advance offset for every received update, including non-text/filtered updates.
    if (updateId >= _offset) _offset = updateId + 1;

    JsonObject messageObject = update["message"].as<JsonObject>();
    if (messageObject.isNull() || messageObject["text"].isNull()) continue;
    if (_messageCount >= _updateLimit) break;

    String chatId = int64ToString(messageObject["chat"]["id"].as<int64_t>());
    String userId = int64ToString(messageObject["from"]["id"].as<int64_t>());

    // A configured chat list and user list must both match.
    // IDs inside each list are alternatives (OR).
    if (!_isAllowed(chatId, userId)) continue;

    AViShaTelegramMessage &message = _messages[_messageCount];
    message.updateId = updateId;
    message.chatId = chatId;
    message.chatType = messageObject["chat"]["type"].as<String>();
    message.userId = userId;
    message.username = messageObject["from"]["username"].as<String>();
    message.firstName = messageObject["from"]["first_name"].as<String>();
    message.text = messageObject["text"].as<String>();

    _parseCommand(message);
    _messageCount++;
  }

  return true;
}

bool AViShaTelegram::_isAllowed(
  const String &chatId,
  const String &userId
) const {
  bool chatMatched = (_allowedChatCount == 0);
  for (uint8_t i = 0; i < _allowedChatCount; i++) {
    if (_allowedChatIds[i] == chatId) {
      chatMatched = true;
      break;
    }
  }
  if (!chatMatched) return false;

  bool userMatched = (_allowedUserCount == 0);
  for (uint8_t i = 0; i < _allowedUserCount; i++) {
    if (_allowedUserIds[i] == userId) {
      userMatched = true;
      break;
    }
  }

  return userMatched;
}

uint8_t AViShaTelegram::getMessageCount() const {
  return _messageCount;
}

bool AViShaTelegram::getMessage(
  uint8_t index,
  AViShaTelegramMessage &message
) const {
  if (index >= _messageCount) return false;
  message = _messages[index];
  return true;
}

bool AViShaTelegram::sendMessage(
  const String &text,
  const char *parseMode
) {
  if (_defaultChatId.length() == 0) {
    _lastError = "Default Chat ID belum diatur.";
    return false;
  }

  return sendMessageTo(_defaultChatId, text, parseMode);
}

bool AViShaTelegram::sendMessageTo(
  const String &chatId,
  const String &text,
  const char *parseMode
) {
  if (chatId.length() == 0) {
    _lastError = "Chat ID kosong.";
    return false;
  }

  JsonDocument doc;
  doc["chat_id"] = chatId;
  doc["text"] = text;
  if (parseMode && parseMode[0]) doc["parse_mode"] = parseMode;

  String body;
  serializeJson(doc, body);

  String response;
  return request("sendMessage", body, response);
}

bool AViShaTelegram::request(
  const String &method,
  const String &jsonBody,
  String &response
) {
  return _performRequest(method, jsonBody, "", true, response, _timeout);
}

bool AViShaTelegram::requestGet(
  const String &method,
  const String &queryString,
  String &response
) {
  return _performRequest(method, "", queryString, false, response, _timeout);
}

bool AViShaTelegram::_performRequest(
  const String &method,
  const String &body,
  const String &queryString,
  bool usePost,
  String &response,
  unsigned long timeoutMs
) {
  response = "";
  _rawResponse = "";
  _lastError = "";
  _retryAfter = 0;

  if (!_started) {
    _lastError = "Telegram belum dimulai. Panggil begin().";
    return false;
  }

  for (uint8_t attempt = 0; attempt <= _maxRetries; attempt++) {
    _retryAfter = 0;
    if (!isWiFiConnected()) {
      _httpCode = 0;
      _lastError = "WiFi tidak terhubung. Tunggu hingga koneksi pulih.";
      return false;
    }

    WiFiClientSecure client;
    _configureTLS(client);

    HTTPClient http;
    http.setTimeout(timeoutMs);

    String url = _url(method);
    if (!usePost && queryString.length() > 0) {
      url += queryString.startsWith("?") ? queryString : "?" + queryString;
    }

    bool requestSent = false;
    response = "";

    if (!http.begin(client, url)) {
      _httpCode = 0;
      _lastError = "Gagal memulai koneksi Telegram.";
    } else {
      if (usePost && !_hasHeader("Content-Type")) {
        http.addHeader("Content-Type", "application/json");
      }

      for (uint8_t i = 0; i < _headerCount; i++) {
        http.addHeader(_headers[i].name, _headers[i].value);
      }

      requestSent = true;
      _httpCode = usePost ? http.POST(body) : http.GET();
      response = _httpCode > 0 ? http.getString() : "";
      if (_httpCode <= 0) {
        _lastError = http.errorToString(_httpCode);
      }
      http.end();
    }

    _rawResponse = response;

    if (response.length() > 0) {
      JsonDocument errorDoc;
      if (!deserializeJson(errorDoc, response)) {
        _retryAfter = errorDoc["parameters"]["retry_after"] | 0;
      }
    }

    if (_httpCode == 200) {
      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, response);
      if (error) {
        _lastError = String("JSON Telegram tidak valid: ") + error.c_str();
        return false;
      }

      if (doc["ok"] | false) {
        _lastError = "";
        return true;
      }

      _lastError = doc["description"].as<String>();
      if (_lastError.length() == 0) {
        _lastError = "Telegram API mengembalikan error.";
      }
      if (_retryAfter == 0 || attempt >= _maxRetries) return false;
    } else {
      if (_lastError.length() == 0) {
        _lastError = "Telegram HTTP error: " + String(_httpCode);
      }

      const bool retryableStatus =
        _httpCode == 408 ||
        _httpCode == 425 ||
        _httpCode == 429 ||
        (_httpCode >= 500 && _httpCode <= 599);

      const bool retryablePost = !requestSent || _httpCode == 429;
      const bool retryableGet = !requestSent || _httpCode <= 0 || retryableStatus;

      if (attempt >= _maxRetries ||
          (usePost ? !retryablePost : !retryableGet)) {
        if (_httpCode == 429 && _retryAfter > 0) {
          _lastError += " (retry_after: " + String(_retryAfter) + " detik)";
        }
        return false;
      }
    }

    if (attempt >= _maxRetries) return false;

    uint64_t waitMs = 0;
    if (_retryAfter > 0) {
      waitMs = (uint64_t)_retryAfter * 1000ULL;
    } else {
      uint32_t backoff = _retryDelayMs;
      for (uint8_t i = 0; i < attempt && backoff < 30000UL; i++) {
        backoff *= 2;
        if (backoff > 30000UL) backoff = 30000UL;
      }
      waitMs = backoff;
    }

    while (waitMs > 0) {
      if (_asyncRunning && _asyncStopRequested) {
        _lastError = "Retry dibatalkan karena background polling dihentikan.";
        return false;
      }

      const uint32_t slice = waitMs > 250ULL ? 250UL : (uint32_t)waitMs;
      delay(slice);
      waitMs -= slice;
    }
  }

  return false;
}


bool AViShaTelegram::startAsyncPolling(
  MessageCallback callback,
  void *context,
  uint32_t pollIntervalMs,
  uint8_t longPollSeconds,
  uint32_t taskStackSize,
  UBaseType_t taskPriority
) {
  if (!_started) {
    _lastError = "Telegram belum dimulai. Panggil begin() sebelum startAsyncPolling().";
    return false;
  }

  if (!callback) {
    _lastError = "Callback pesan tidak boleh kosong.";
    return false;
  }

  if (_asyncRunning || _asyncTaskHandle != nullptr) {
    _lastError = "Background polling sudah berjalan atau sedang dihentikan.";
    return false;
  }

  if (longPollSeconds > 50) longPollSeconds = 50;
  if (pollIntervalMs < 100) pollIntervalMs = 100;
  if (taskStackSize < 8192) taskStackSize = 8192;

  _asyncCallback = callback;
  _asyncCallbackContext = context;
  _asyncPollIntervalMs = pollIntervalMs;
  _asyncLongPollSeconds = longPollSeconds;
  _asyncStopRequested = false;
  _asyncRunning = true;

  const BaseType_t result = xTaskCreate(
    _asyncTaskEntry,
    "AViShaTelegram",
    taskStackSize,
    this,
    taskPriority,
    &_asyncTaskHandle
  );

  if (result != pdPASS) {
    _asyncTaskHandle = nullptr;
    _asyncRunning = false;
    _asyncCallback = nullptr;
    _asyncCallbackContext = nullptr;
    _lastError = "Gagal membuat FreeRTOS task. Periksa ketersediaan heap dan stack.";
    return false;
  }

  _lastError = "";
  return true;
}

void AViShaTelegram::stopAsyncPolling() {
  if (_asyncRunning) _asyncStopRequested = true;
}

bool AViShaTelegram::isAsyncPolling() const {
  return _asyncRunning;
}

void AViShaTelegram::_asyncTaskEntry(void *parameter) {
  AViShaTelegram *self = static_cast<AViShaTelegram *>(parameter);
  if (self) self->_asyncTaskLoop();
  vTaskDelete(nullptr);
}

void AViShaTelegram::_asyncTaskLoop() {
  uint32_t lastReconnectAttempt = 0;

  while (!_asyncStopRequested) {
    if (!isWiFiConnected()) {
      const uint32_t now = millis();
      if (_wifiAutoReconnect &&
          (lastReconnectAttempt == 0 || now - lastReconnectAttempt >= 5000UL)) {
        WiFi.reconnect();
        lastReconnectAttempt = now;
      }
      vTaskDelay(pdMS_TO_TICKS(1000));
      continue;
    }

    if (getUpdates(_asyncLongPollSeconds)) {
      const uint8_t count = getMessageCount();
      for (uint8_t i = 0; i < count; i++) {
        AViShaTelegramMessage message;
        if (!getMessage(i, message)) continue;
        if (_asyncCallback) {
          _asyncCallback(message, _asyncCallbackContext);
        }
      }
    }

    if (!_asyncStopRequested && _asyncPollIntervalMs > 0) {
      vTaskDelay(pdMS_TO_TICKS(_asyncPollIntervalMs));
    }
  }

  _asyncCallback = nullptr;
  _asyncCallbackContext = nullptr;
  _asyncTaskHandle = nullptr;
  _asyncRunning = false;
}

int AViShaTelegram::getHTTPCode() const { return _httpCode; }
int64_t AViShaTelegram::getOffset() const { return _offset; }
void AViShaTelegram::setOffset(int64_t offset) { _offset = offset; }
const String &AViShaTelegram::getRawResponse() const { return _rawResponse; }
const String &AViShaTelegram::getLastError() const { return _lastError; }

String AViShaTelegram::_url(const String &method) const {
  return String("https://api.telegram.org/bot") + _botToken + "/" + method;
}

void AViShaTelegram::_configureTLS(WiFiClientSecure &client) const {
  if (_insecureTLS) {
    client.setInsecure();
  } else if (_rootCA) {
    client.setCACert(_rootCA);
  }
}

bool AViShaTelegram::_hasHeader(const char *name) const {
  if (!name) return false;

  for (uint8_t i = 0; i < _headerCount; i++) {
    if (_headers[i].name.equalsIgnoreCase(name)) return true;
  }

  return false;
}

void AViShaTelegram::_parseCommand(AViShaTelegramMessage &message) const {
  message.command = "";
  message.args = "";

  String text = message.text;
  text.trim();
  if (!text.startsWith("/")) return;

  // Find the first whitespace, not only a literal space.
  size_t separator = text.length();
  for (size_t i = 0; i < text.length(); i++) {
    if (isspace((unsigned char)text[i])) {
      separator = i;
      break;
    }
  }

  String firstToken = text.substring(0, separator);
  if (separator < text.length()) {
    message.args = text.substring(separator + 1);
    message.args.trim();
  }

  firstToken.remove(0, 1); // Remove slash.
  const int mention = firstToken.indexOf('@');
  if (mention >= 0) firstToken = firstToken.substring(0, mention);
  firstToken.toLowerCase();
  message.command = firstToken;
}
