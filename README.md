# AViShaTelegram 1.4.0

Library client Telegram Bot API untuk ESP32. Library tidak menjalankan command, tidak membalas otomatis, dan tidak melakukan polling otomatis. Sketch menentukan kapan mengambil pesan, command apa yang tersedia, siapa yang boleh mengakses bot, dan bagaimana membalasnya.

## Urutan belajar contoh

Buka **File > Examples > AViShaTelegram** setelah library diinstal.

1. `01_SendMessage` — mengirim pesan keluar saja.
2. `02_ManualPolling` — polling manual, membaca pesan, parsing command, dan membuat balasan sendiri.
3. `03_RawBotAPI` — menggunakan method Bot API lain melalui raw GET dan POST.
4. `04_AccessControl` — membatasi satu chat dan satu pengirim.
5. `05_Combined_AI_Telegram` — contoh integrasi dengan library AViShaAI.
6. `06_MultiChatUserAccess` — allowlist beberapa chat/grup dan beberapa user sekaligus.
7. `07_AsyncPolling` — background polling dengan API start/stop di library.
8. `08_PersistentOffset` — menyimpan offset Telegram menggunakan Preferences/NVS.
9. `09_ReliabilityStatus` — retry, auto reconnect awareness, dan validasi token.
10. `10_FreeRTOSDiagnostics` — memeriksa DNS, heap internal, dan sisa stack saat polling dari FreeRTOS task.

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

## Multi-chat dan multi-user

Versi 1.3.0 mendukung maksimal 20 Chat ID dan 20 User ID. Tambahkan ID yang diizinkan satu per satu:

```cpp
bot.addAllowedChatId("-1001234567890"); // Grup 1
bot.addAllowedChatId("-1009876543210"); // Grup 2
bot.addAllowedChatId("123456789");      // Chat pribadi

bot.addAllowedUserId("111111111"); // User 1
bot.addAllowedUserId("222222222"); // User 2
bot.addAllowedUserId("333333333"); // User 3
```

Aturan filternya:

- Beberapa ID di daftar chat menggunakan **OR**. Pesan boleh berasal dari salah satu chat yang terdaftar.
- Beberapa ID di daftar user juga menggunakan **OR**. Pengirim boleh salah satu user yang terdaftar.
- Jika kedua daftar diisi, daftar chat dan daftar user menggunakan **AND**. Pesan harus berasal dari chat yang diizinkan sekaligus dikirim oleh user yang diizinkan.
- Daftar kosong berarti tidak ada filter untuk kategori tersebut. Contohnya, isi daftar chat saja untuk mengizinkan semua anggota dari grup-grup yang terdaftar.
- ID duplikat tidak ditambahkan dua kali. `addAllowed...` mengembalikan `false` jika ID kosong atau kapasitas sudah penuh.

Untuk menghapus atau mengatur ulang daftar:

```cpp
bot.removeAllowedChatId("-1001234567890");
bot.removeAllowedUserId("222222222");

bot.clearAllowedChats();
bot.clearAllowedUsers();
```

Fungsi lama `setAllowedChatId()` dan `setAllowedUserId()` tetap tersedia agar sketch versi sebelumnya tetap kompatibel. Setter tersebut menghapus daftar kategori terkait, lalu mengisinya dengan satu ID. Berikan `nullptr` atau string kosong untuk menghapus filter kategori itu.

## Contoh polling manual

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

## Background polling

`startAsyncPolling(callback, context, intervalMs, longPollSeconds)` menjalankan polling di FreeRTOS task. Callback berjalan di dalam task tersebut. Pemanggilan HTTP tetap blocking di task Telegram, tetapi `loop()` utama dapat berjalan bersamaan.

`stopAsyncPolling()` meminta task berhenti dengan aman setelah request aktif dan batch pesan yang diterima selesai diproses. Periksa `isAsyncPolling()` untuk mengetahui apakah task masih berjalan. Jangan memulai task baru sampai task sebelumnya benar-benar berhenti.

Selama background polling aktif, jangan memanggil method lain seperti `sendMessage()`, `getUpdates()`, atau `request()` dari `loop()` maupun task lain. Operasi bot dilakukan dari callback agar satu object tidak diakses bersamaan oleh beberapa task. Callback boleh menggunakan method kirim pesan.

Ukuran stack default adalah 8192 byte. Kebutuhan stack bergantung pada callback dan proses aplikasi; ukur penggunaan stack ketika mengembangkan firmware produksi. Object `AViShaTelegram` harus tetap hidup selama task berjalan; deklarasikan sebagai object global atau pastikan masa hidupnya lebih panjang daripada task.

## Reliability: koneksi, retry, dan token

- `setWiFiAutoReconnect(true)` mengaktifkan auto-reconnect Wi-Fi ESP32 (aktif secara default). Library tidak menyimpan SSID/password dan tidak menggantikan pemanggilan `WiFi.begin()` di sketch.
- `isWiFiConnected()` memeriksa status Wi-Fi saat ini.
- `isReady()` bernilai true jika `begin()` sudah berhasil dan Wi-Fi sedang terhubung. Ini bukan koneksi Telegram persisten; library membuat koneksi HTTPS baru untuk setiap request.
- `setMaxRetries(2)` mengatur jumlah retry (maksimum 5). Default 2.
- `setRetryDelay(500)` mengatur jeda awal retry dalam milidetik. Retry normal memakai exponential backoff hingga 30 detik.
- HTTP 429 mengikuti nilai `parameters.retry_after` dari Telegram. Nilainya dapat dibaca lewat `getRetryAfter()`.
- GET dapat diulang pada kegagalan jaringan sementara, timeout, HTTP 408/425/429, atau HTTP 5xx. POST hanya diulang jika request belum terkirim atau Telegram secara eksplisit menolak dengan HTTP 429, untuk mengurangi risiko pesan duplikat.
- `validateToken()` memanggil `getMe` untuk memeriksa token dan mengambil username melalui `getBotUsername()`.
- Retry bersifat blocking. Pada background polling, waktu tunggu retry hanya memblokir task Telegram, bukan `loop()` utama.

## Offset persisten

Contoh `08_PersistentOffset` menunjukkan cara menyimpan `getOffset()` ke Preferences/NVS. Contoh menyimpan offset setelah seluruh pesan dalam satu batch selesai diproses. Penyimpanan offset adalah pilihan aplikasi; library tidak memaksa penggunaan Preferences.

## Diagnostik FreeRTOS

Contoh `10_FreeRTOSDiagnostics` adalah contoh diagnostik terpisah yang menggunakan task buatan sketch. Contoh ini mencetak hasil DNS lookup `api.telegram.org`, free heap, free internal heap, largest internal heap block, dan stack high-water mark sebelum serta sesudah request.

Gunakan contoh ini saat menyelidiki kegagalan HTTPS yang hanya muncul dari FreeRTOS task. Bandingkan hasil DNS, heap, stack, HTTP code, dan error dengan contoh polling manual yang berhasil. Contoh ini bukan pengganti `07_AsyncPolling`; untuk aplikasi normal, gunakan API background polling yang dikelola library.

## Data pesan

`AViShaTelegramMessage` menyediakan:

- `updateId` — ID update Telegram.
- `chatId` — ID chat dalam bentuk String.
- `chatType` — jenis chat: `private`, `group`, atau `supergroup`.
- `userId` — ID pengirim dalam bentuk String.
- `username` dan `firstName` — identitas publik dari pengirim.
- `text` — isi pesan.
- `command` — command tanpa `/` dan tanpa mention bot, misalnya `ask`.
- `args` — teks setelah command, misalnya `Jelaskan ESP32`.
- `isCommand()` — true jika pesan diawali command.
- `isGroup()` — true jika chat bertipe group atau supergroup.
- `isPrivateChat()` — true jika chat bertipe private.

Contoh pemeriksaan jenis chat:

```cpp
if (message.isGroup()) {
  Serial.println("Pesan berasal dari grup.");
}

if (message.isPrivateChat()) {
  Serial.println("Pesan berasal dari chat pribadi.");
}
```

Helper pesan mengekspos pesan teks dari `message.text`. Media, callback query, edited message, dan update jenis lain dapat ditangani dengan menambah parser sendiri atau menggunakan raw API.

## API

| Fungsi | Kegunaan |
|---|---|
| `setBotToken(token)` | Mengatur token bot |
| `setDefaultChatId(chatId)` | Chat tujuan untuk `sendMessage()` |
| `setAllowedChatId(chatId)` | Mengganti daftar chat dengan nol atau satu ID |
| `addAllowedChatId(chatId)` | Menambahkan chat ke allowlist; maksimum 20 |
| `removeAllowedChatId(chatId)` | Menghapus chat dari allowlist |
| `clearAllowedChats()` | Mengosongkan allowlist chat |
| `getAllowedChatCount()` | Jumlah chat dalam allowlist |
| `setAllowedUserId(userId)` | Mengganti daftar user dengan nol atau satu ID |
| `addAllowedUserId(userId)` | Menambahkan user ke allowlist; maksimum 20 |
| `removeAllowedUserId(userId)` | Menghapus user dari allowlist |
| `clearAllowedUsers()` | Mengosongkan allowlist user |
| `getAllowedUserCount()` | Jumlah user dalam allowlist |
| `setTimeout(ms)` | Timeout HTTP default |
| `setWiFiAutoReconnect(enabled)` | Mengaktifkan/menonaktifkan auto reconnect Wi-Fi |
| `isWiFiConnected()` / `isReady()` | Memeriksa status Wi-Fi dan kesiapan library |
| `setMaxRetries(n)` / `getMaxRetries()` | Jumlah retry otomatis; maksimum 5 |
| `setRetryDelay(ms)` | Jeda awal exponential backoff |
| `getRetryAfter()` | Nilai retry_after terakhir dari Telegram |
| `validateToken()` / `getBotUsername()` | Memvalidasi token melalui getMe dan membaca username bot |
| `startAsyncPolling(callback, ...)` | Memulai polling di FreeRTOS task |
| `stopAsyncPolling()` / `isAsyncPolling()` | Meminta berhenti dan memeriksa status task |
| `setUpdateLimit(n)` | Jumlah update yang diminta, 1–10 |
| `setHeader(name, value)` | Header HTTP tambahan; maksimum 10 |
| `clearHeaders()` | Menghapus header tambahan |
| `setCACert(ca)` | Memasang root CA untuk validasi TLS |
| `setInsecureTLS(true)` | Menonaktifkan validasi TLS untuk pengujian saja |
| `begin()` | Memvalidasi konfigurasi token dan koneksi Wi-Fi; belum memanggil getMe |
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

## Catatan untuk grup Telegram

Library bisa memproses pesan teks yang diterima dari grup maupun supergroup. Namun, pesan yang dikirim anggota ke grup belum tentu diteruskan Telegram ke bot. Privacy Mode aktif secara default: bot umumnya menerima command yang ditujukan kepadanya dan pesan yang relevan dengan bot, bukan seluruh percakapan grup. Atur privacy melalui BotFather atau jadikan bot admin hanya bila kebutuhan aplikasi memang memerlukannya. Perubahan privacy dapat memerlukan bot dikeluarkan lalu ditambahkan kembali ke grup.

Dokumentasi: [Telegram Bot Features — Group Chats and Privacy Mode](https://core.telegram.org/bots/features).

## Polling dan timeout

`getUpdates(5)` meminta Telegram menunggu update hingga 5 detik. Library otomatis menaikkan timeout HTTP minimum menjadi sekitar 10 detik untuk memberi margin koneksi. Untuk penggunaan umum, polling non-blocking dengan `getUpdates(0)` dan interval `millis()` memberi kontrol lebih besar kepada sketch.

Offset diperbarui untuk update yang diterima, termasuk update non-teks dan pesan yang ditolak oleh filter akses. Jika perangkat reboot dan ingin melanjutkan offset lama, simpan `getOffset()` ke penyimpanan nonvolatile dan panggil `setOffset()` sebelum polling.

## Catatan keamanan

- `setInsecureTLS(true)` hanya untuk pengujian. Gunakan `setCACert()` pada perangkat produksi.
- Token bot bersifat rahasia. Jangan unggah token ke repository publik.
- Tanpa allowlist, library menerima pesan dari semua chat dan user yang diteruskan Telegram.
- Allowlist membatasi pesan yang diteruskan ke sketch, bukan hak akses untuk setiap command. Atur role, admin, dan izin command di sketch sesuai kebutuhan aplikasi.
- `sendMessageTo()` dapat mengirim ke chat ID yang ditentukan sketch; fungsi ini tidak dibatasi oleh allowlist pesan masuk.
- Satu pemanggilan `getUpdates()` bersifat blocking selama waktu long polling yang dipilih.

## Dependency dan target

- ESP32 Arduino Core
- ArduinoJson 7.x

## Catatan background task

Jangan mengakses satu object `AViShaTelegram` dari beberapa task secara bersamaan. Gunakan callback background untuk mengirim balasan, dan gunakan `stopAsyncPolling()` untuk meminta task berhenti. Fungsi stop bersifat graceful dan tidak memotong request HTTPS yang sedang berlangsung.
