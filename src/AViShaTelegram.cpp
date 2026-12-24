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
}

void AViShaTelegram::setBotToken(const char *token) {
  _botToken = token ? token : "";
}

void AViShaTelegram::setDefaultChatId(const char *chatId) {
  _defaultChatId = chatId ? chatId : "";
}

void AViShaTelegram::setAllowedChatId(const char *chatId) {
  _allowedChatId = chatId ? chatId : "";
}

void AViShaTelegram::setAllowedUserId(const char *userId) {
  _allowedUserId = userId ? userId : "";
}

void AViShaTelegram::setTimeout(unsigned long timeoutMs) {
  _timeout = timeoutMs;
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

  _started = true;
  return true;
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

    // If both filters are configured, both must match.
    if (_allowedChatId.length() > 0 && chatId != _allowedChatId) continue;
    if (_allowedUserId.length() > 0 && userId != _allowedUserId) continue;

    AViShaTelegramMessage &message = _messages[_messageCount];
    message.updateId = updateId;
    message.chatId = chatId;
    message.userId = userId;
    message.username = messageObject["from"]["username"].as<String>();
    message.firstName = messageObject["from"]["first_name"].as<String>();
    message.text = messageObject["text"].as<String>();

    _parseCommand(message);
    _messageCount++;
  }

  return true;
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

  if (!_started) {
    _lastError = "Telegram belum dimulai. Panggil begin().";
    return false;
  }

  if (WiFi.status() != WL_CONNECTED) {
    _lastError = "WiFi tidak terhubung.";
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

  if (!http.begin(client, url)) {
    _lastError = "Gagal memulai koneksi Telegram.";
    return false;
  }

  if (usePost && !_hasHeader("Content-Type")) {
    http.addHeader("Content-Type", "application/json");
  }

  for (uint8_t i = 0; i < _headerCount; i++) {
    http.addHeader(_headers[i].name, _headers[i].value);
  }

  _httpCode = usePost ? http.POST(body) : http.GET();
  response = _httpCode > 0 ? http.getString() : "";
  _rawResponse = response;

  if (_httpCode <= 0) {
    _lastError = http.errorToString(_httpCode);
  }

  http.end();

  if (_httpCode != 200) {
    if (_lastError.length() == 0) {
      _lastError = "Telegram HTTP error: " + String(_httpCode);
    }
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

  return true;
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
