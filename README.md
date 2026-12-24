# AViShaTelegram 1.2.0

Library client Telegram Bot API untuk ESP32. Library tidak menjalankan command, tidak membalas otomatis, dan tidak memiliki polling otomatis. Sketch menentukan kapan mengambil pesan, command apa yang tersedia, dan bagaimana membalasnya.

## Urutan belajar contoh

Buka **File > Examples > AViShaTelegram** setelah library diinstal.

1. `01_SendMessage` — mengirim pesan keluar saja, tanpa membaca pesan masuk.
2. `02_ManualPolling` — polling manual, membaca pesan, parsing command, dan membuat balasan sendiri.
3. `03_RawBotAPI` — menggunakan method Bot API lain melalui raw GET dan POST.
4. `04_AccessControl` — membatasi chat dan pengirim yang boleh menggunakan bot.
5. `05_Combined_AI_Telegram` — contoh integrasi dengan library AViShaAI (install kedua library).

## Contoh dasar

```cpp
AViShaTelegram bot;

bot.setBotToken(BOT_TOKEN);
bot.setDefaultChatId(CHAT_ID);
bot.setAllowedChatId(CHAT_ID);
bot.setInsecureTLS(true); // Testing only.

if (!bot.begin()) {
  Serial.println(bot.getLastError());
}

bot.sendMessage("ESP32 online.");
```

## Polling manual

```cpp
if (bot.getUpdates()) {
  for (uint8_t i = 0; i < bot.getMessageCount(); i++) {
    AViShaTelegramMessage message;
    if (!bot.getMessage(i, message)) continue;

    if (message.command == "status") {
      bot.sendMessageTo(message.chatId, "ESP32 online");
    }
  }
}
```

Library tidak memanggil `getUpdates()` dari `loop()` secara otomatis. Atur interval polling dengan `millis()` di sketch agar mudah dikombinasikan dengan sensor, aktuator, atau task lain.

## Data pesan

`AViShaTelegramMessage` menyediakan:

- `updateId` — ID update Telegram.
- `chatId` — ID chat dalam bentuk String.
- `userId` — ID pengirim dalam bentuk String.
- `username` dan `firstName` — identitas publik dari pesan.
- `text` — isi pesan.
- `command` — command tanpa `/` dan tanpa mention bot, misalnya `ask`.
- `args` — teks setelah command, misalnya `Jelaskan ESP32`.
- `isCommand()` — true jika pesan diawali command.

Saat ini helper pesan mengekspos pesan teks dari `message.text`. Media, callback query, edited message, dan update jenis lain dapat ditangani dengan menambah parser sendiri atau menggunakan raw API.

## API

| Fungsi | Kegunaan |
|---|---|
| `setBotToken(token)` | Mengatur token bot |
| `setDefaultChatId(chatId)` | Chat tujuan untuk `sendMessage()` |
| `setAllowedChatId(chatId)` | Filter satu chat; kosong berarti tanpa filter chat |
| `setAllowedUserId(userId)` | Filter satu pengirim; kosong berarti tanpa filter user |
| `setTimeout(ms)` | Timeout HTTP default |
| `setUpdateLimit(n)` | Jumlah update yang diminta, 1–10 |
| `setHeader(name, value)` | Header HTTP tambahan; maksimum 10 |
| `clearHeaders()` | Menghapus header tambahan |
| `setCACert(ca)` | Memasang root CA untuk validasi TLS |
| `setInsecureTLS(true)` | Menonaktifkan validasi TLS untuk pengujian saja |
| `begin()` | Memvalidasi token dan koneksi WiFi |
| `getUpdates(seconds)` | Mengambil pesan secara manual; long poll 0–50 detik |
| `getMessageCount()` | Jumlah pesan teks yang lolos filter |
| `getMessage(index, message)` | Menyalin pesan berdasarkan index |
| `sendMessage(text, parseMode)` | Mengirim ke default chat |
| `sendMessageTo(chatId, text, parseMode)` | Mengirim ke chat tertentu |
| `request(method, json, response)` | Raw Bot API POST JSON |
| `requestGet(method, query, response)` | Raw Bot API GET dengan query opsional |
| `getHTTPCode()` | HTTP status terakhir |
| `getOffset()` / `setOffset()` | Membaca/mengatur offset polling |
| `getRawResponse()` | Body JSON response terakhir |
| `getLastError()` | Pesan error terakhir |

Jika `setAllowedChatId()` dan `setAllowedUserId()` sama-sama diisi, keduanya harus cocok agar pesan diteruskan ke sketch. Ini membantu membatasi command pada chat dan pengguna tertentu.

## Polling dan timeout

`getUpdates(5)` meminta Telegram menunggu update hingga 5 detik. Library otomatis menaikkan timeout HTTP minimum menjadi sekitar 10 detik untuk memberi margin koneksi. Untuk penggunaan umum, polling non-blocking dengan `getUpdates(0)` dan interval `millis()` memberi kontrol lebih besar kepada sketch.

Offset diperbarui untuk update yang diterima, termasuk update non-teks dan pesan yang ditolak oleh filter akses. Jika perangkat reboot dan ingin melanjutkan offset lama, simpan `getOffset()` ke penyimpanan nonvolatile dan panggil `setOffset()` sebelum polling.

## Catatan keamanan

- `setInsecureTLS(true)` hanya untuk pengujian. Gunakan `setCACert()` pada perangkat produksi.
- Token bot bersifat rahasia. Jangan unggah token ke repository publik.
- Tanpa allowlist, library menerima semua chat. Atur `setAllowedChatId()` dan, terutama untuk grup, `setAllowedUserId()` sesuai kebutuhan.
- Satu pemanggilan `getUpdates()` bersifat blocking selama waktu long polling yang dipilih.

## Dependency dan target

- ESP32 Arduino Core
- ArduinoJson 7.x
