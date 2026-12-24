#ifndef AVISHA_TELEGRAM_H
#define AVISHA_TELEGRAM_H

#include <Arduino.h>

// Parsed text message returned by getUpdates().
struct AViShaTelegramMessage {
  int64_t updateId;
  String chatId;
  String userId;
  String username;
  String firstName;
  String text;
  String command;  // No leading slash; bot mention is removed.
  String args;     // Text after command.

  AViShaTelegramMessage();
  bool isCommand() const;
};

// Manual Telegram Bot API client. The sketch controls polling and command flow.
class AViShaTelegram {
public:
  AViShaTelegram();

  // Configuration. Connect WiFi in the sketch before begin().
  void setBotToken(const char *token);
  void setDefaultChatId(const char *chatId);
  void setAllowedChatId(const char *chatId); // Empty = no chat filter.
  void setAllowedUserId(const char *userId); // Empty = no sender filter.
  void setTimeout(unsigned long timeoutMs);
  void setUpdateLimit(uint8_t limit);        // 1..10 messages per getUpdates call.
  void setInsecureTLS(bool enabled);         // Testing only.
  void setCACert(const char *rootCACertificate);

  // Additional HTTP headers, maximum 10. Setting an existing name replaces it.
  bool setHeader(const char *name, const char *value);
  void clearHeaders();

  bool begin();

  // Explicit polling. longPollSeconds is Telegram's server-side wait (0..50).
  // The internal HTTP timeout is raised when necessary to cover long polling.
  // Only text messages are exposed as AViShaTelegramMessage.
  bool getUpdates(uint8_t longPollSeconds = 0);
  uint8_t getMessageCount() const;
  bool getMessage(uint8_t index, AViShaTelegramMessage &message) const;

  // Send a text message to the default chat or a selected chat.
  // parseMode can be nullptr, "HTML", "Markdown", or "MarkdownV2".
  bool sendMessage(const String &text, const char *parseMode = nullptr);
  bool sendMessageTo(
    const String &chatId,
    const String &text,
    const char *parseMode = nullptr
  );

  // Raw Bot API helpers. jsonBody/queryString are supplied by the sketch.
  // request() sends POST JSON; requestGet() sends GET with an optional query string.
  bool request(
    const String &method,
    const String &jsonBody,
    String &response
  );
  bool requestGet(
    const String &method,
    const String &queryString,
    String &response
  );

  // Last result / polling state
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

  String _botToken;
  String _defaultChatId;
  String _allowedChatId;
  String _allowedUserId;
  String _rawResponse;
  const char *_rootCA;
  unsigned long _timeout;
  int _httpCode;
  int64_t _offset;
  bool _insecureTLS;
  bool _started;
  String _lastError;
  AViShaTelegramMessage _messages[MAX_MESSAGES];
  uint8_t _messageCount;
  uint8_t _updateLimit;
  Header _headers[MAX_HEADERS];
  uint8_t _headerCount;

  String _url(const String &method) const;
  void _configureTLS(class WiFiClientSecure &client) const;
  bool _hasHeader(const char *name) const;
  void _parseCommand(AViShaTelegramMessage &message) const;
  bool _performRequest(
    const String &method,
    const String &body,
    const String &queryString,
    bool usePost,
    String &response,
    unsigned long timeoutMs
  );
};

#endif
