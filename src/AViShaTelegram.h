#ifndef AVISHA_TELEGRAM_H
#define AVISHA_TELEGRAM_H

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

struct AViShaTelegramMessage {
  int64_t updateId;
  String chatId;
  String chatType;
  String userId;
  String username;
  String firstName;
  String text;
  String command;
  String args;

  AViShaTelegramMessage();
  bool isCommand() const;
  bool isGroup() const;
  bool isPrivateChat() const;
};

class AViShaTelegram {
public:
  typedef void (*MessageCallback)(const AViShaTelegramMessage &message, void *context);

  AViShaTelegram();

  void setBotToken(const char *token);
  void setDefaultChatId(const char *chatId);
  void setWiFiAutoReconnect(bool enabled);
  bool isWiFiConnected() const;
  bool isReady() const;

  void setAllowedChatId(const char *chatId);
  void setAllowedUserId(const char *userId);
  bool addAllowedChatId(const char *chatId);
  bool removeAllowedChatId(const char *chatId);
  void clearAllowedChats();
  uint8_t getAllowedChatCount() const;
  bool addAllowedUserId(const char *userId);
  bool removeAllowedUserId(const char *userId);
  void clearAllowedUsers();
  uint8_t getAllowedUserCount() const;

  void setTimeout(unsigned long timeoutMs);
  void setUpdateLimit(uint8_t limit);
  void setMaxRetries(uint8_t retries);
  void setRetryDelay(uint16_t baseDelayMs);
  uint8_t getMaxRetries() const;
  uint32_t getRetryAfter() const;

  void setInsecureTLS(bool enabled);
  void setCACert(const char *rootCACertificate);
  bool setHeader(const char *name, const char *value);
  void clearHeaders();

  // Checks token configuration and WiFi state; does not call getMe().
  bool begin();
  bool validateToken();
  const String &getBotUsername() const;

  bool getUpdates(uint8_t longPollSeconds = 0);
  uint8_t getMessageCount() const;
  bool getMessage(uint8_t index, AViShaTelegramMessage &message) const;

  // Callback executes in the FreeRTOS task. Avoid concurrent bot API calls
  // from loop() or other tasks while background polling is active.
  bool startAsyncPolling(
    MessageCallback callback,
    void *context = nullptr,
    uint32_t pollIntervalMs = 1000,
    uint8_t longPollSeconds = 0,
    uint32_t taskStackSize = 8192,
    UBaseType_t taskPriority = 1
  );
  void stopAsyncPolling();
  bool isAsyncPolling() const;

  bool sendMessage(const String &text, const char *parseMode = nullptr);
  bool sendMessageTo(const String &chatId, const String &text, const char *parseMode = nullptr);

  bool request(const String &method, const String &jsonBody, String &response);
  bool requestGet(const String &method, const String &queryString, String &response);

  int getHTTPCode() const;
  int64_t getOffset() const;
  void setOffset(int64_t offset);
  const String &getRawResponse() const;
  const String &getLastError() const;

private:
  struct Header {
    String name;
    String value;
  };

  static const uint8_t MAX_MESSAGES = 10;
  static const uint8_t MAX_HEADERS = 10;
  static const uint8_t MAX_ALLOWED_IDS = 20;
  static const uint8_t MAX_RETRIES = 5;

  String _botToken;
  String _defaultChatId;
  String _allowedChatIds[MAX_ALLOWED_IDS];
  String _allowedUserIds[MAX_ALLOWED_IDS];
  uint8_t _allowedChatCount;
  uint8_t _allowedUserCount;
  String _rawResponse;
  const char *_rootCA;
  unsigned long _timeout;
  int _httpCode;
  int64_t _offset;
  bool _insecureTLS;
  bool _started;
  bool _wifiAutoReconnect;
  String _lastError;
  String _botUsername;
  AViShaTelegramMessage _messages[MAX_MESSAGES];
  uint8_t _messageCount;
  uint8_t _updateLimit;
  Header _headers[MAX_HEADERS];
  uint8_t _headerCount;

  uint8_t _maxRetries;
  uint16_t _retryDelayMs;
  uint32_t _retryAfter;

  volatile bool _asyncRunning;
  volatile bool _asyncStopRequested;
  TaskHandle_t _asyncTaskHandle;
  MessageCallback _asyncCallback;
  void *_asyncCallbackContext;
  uint32_t _asyncPollIntervalMs;
  uint8_t _asyncLongPollSeconds;

  String _url(const String &method) const;
  void _configureTLS(class WiFiClientSecure &client) const;
  bool _hasHeader(const char *name) const;
  bool _isAllowed(const String &chatId, const String &userId) const;
  void _parseCommand(AViShaTelegramMessage &message) const;
  bool _performRequest(const String &method, const String &body, const String &queryString,
                       bool usePost, String &response, unsigned long timeoutMs);

  static void _asyncTaskEntry(void *parameter);
  void _asyncTaskLoop();
};

#endif
