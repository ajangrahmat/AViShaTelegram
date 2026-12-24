# Changelog

## 1.3.0
- Add allowlists for up to 20 chat IDs and 20 user IDs.
- Add add/remove/clear/count methods for chat and user allowlists.
- Keep the legacy single-ID setters for backward compatibility.
- Add \`chatType\`, \`isGroup()\`, and \`isPrivateChat()\` to parsed messages.
- Add a multi-chat and multi-user access-control example.
- Document allowlist matching rules and Telegram group privacy behavior.

## 1.2.0
- Expose manual Telegram polling; no automatic command handling or loop behavior.
- Add parsed text-message fields and command/argument helper.
- Add configurable chat and user allowlists.
- Add configurable polling limit, HTTP timeout, TLS certificate, and custom headers.
- Add message sending and raw GET/POST Bot API helpers.
- Add standalone send, polling, raw API, access-control, and combined AI examples.
