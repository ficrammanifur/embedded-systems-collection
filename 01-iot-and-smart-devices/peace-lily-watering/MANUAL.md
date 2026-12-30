# 📖 SMART FARM — Buku Manual Pengguna

**Versi:** 2.0 (dengan Fuzzy Irrigation)
**Platform:** ESP32 DevKit V1 + Telegram Bot
**Terakhir diperbarui:** 30 Desember 2026

---

## 📋 Daftar Isi

1. [Tentang Sistem](#1-tentang-sistem)
2. [Komponen Sistem](#2-komponen-sistem)
3. [Tampilan LCD](#3-tampilan-lcd)
4. [Memulai Sistem](#4-memulai-sistem)
5. [Mode Operasi: AUTO vs MANUAL](#5-mode-operasi-auto-vs-manual)
6. [Panduan Perintah Telegram — Status & Info](#6-panduan-perintah-telegram--status--info)
7. [Panduan Perintah Telegram — Kontrol Relay](#7-panduan-perintah-telegram--kontrol-relay)
8. [Panduan Perintah Telegram — LED Strip](#8-panduan-perintah-telegram--led-strip)
9. [Panduan Perintah Telegram — LCD Backlight](#9-panduan-perintah-telegram--lcd-backlight)
10. [Panduan Perintah Telegram — Sensor BH1750](#10-panduan-perintah-telegram--sensor-bh1750)
11. [Panduan Perintah Telegram — Fuzzy Irrigation](#11-panduan-perintah-telegram--fuzzy-irrigation)
12. [Panduan Perintah Telegram — Debug](#12-panduan-perintah-telegram--debug)
13. [Aturan Keamanan (Power Lock)](#13-aturan-keamanan-power-lock)
14. [Tips Penggunaan](#14-tips-penggunaan)
15. [Troubleshooting Cepat](#15-troubleshooting-cepat)
16. [FAQ](#16-faq)

---

## 1. Tentang Sistem

**SMART FARM** adalah sistem pertanian otomatis berbasis ESP32 yang dapat:

- Memantau **4 sensor**: kelembaban tanah, ketinggian air, suhu & kelembaban udara, intensitas cahaya
- Mengontrol **4 relay**: 2 pompa, 1 kipas, 1 supply LED strip
- Mengatur **kecerahan LED** otomatis berdasarkan cahaya
- Mengontrol **semua perangkat** dari jarak jauh lewat **Telegram Bot**
- Menggunakan **fuzzy logic** untuk menentukan kebutuhan penyiraman
- Tetap **berjalan normal** walau internet mati

---

## 2. Komponen Sistem

| Perangkat | Fungsi |
|-----------|--------|
| **ESP32** | Otak sistem |
| **LCD 16x2** | Layar informasi lokal |
| **BH1750** | Sensor cahaya (lux) |
| **Soil Moisture** | Sensor kelembaban tanah |
| **Water Level** | Sensor ketinggian air |
| **DHT22** | Sensor suhu & kelembaban |
| **Pompa 1** | Menyiram tanaman (dari akuarium) |
| **Pompa 2** | Mengisi akuarium (dari tandon) |
| **Kipas** | Pendingin (12V) |
| **LED Strip** | Lampu tanam (5V, PWM) |
| **Relay 4-ch** | Saklar untuk pompa, kipas, LED |
| **MOSFET** | Pengatur kecerahan LED |

---

## 3. Tampilan LCD

### Baris 1 — Status WiFi

| Tampilan | Arti |
|----------|------|
| `192.168.1.x` | ✅ Terhubung WiFi + Internet |
| `WiFi: NO INET` | ⚠️ Terhubung WiFi, tanpa internet |
| `AP:SmartFarm-AP` | 🔌 Mode hotspot (belum connect) |
| `WiFi Connecting` | 🔄 Sedang connect ke WiFi |

### Baris 2 — Status Relay

| Kode | Arti |
|------|------|
| `P1:1` | Pompa 1 ON |
| `P1:0` | Pompa 1 OFF |
| `P2:1` | Pompa 2 ON |
| `P2:0` | Pompa 2 OFF |
| `F:1` | Kipas ON |
| `F:0` | Kipas OFF |

**Contoh:** `P1:1 P2:0 F:0` → Pompa 1 nyala, Pompa 2 & kipas mati.

---

## 4. Memulai Sistem

### Langkah 1 — Nyalakan

1. Nyalakan **main switch** pada pack baterai
2. ESP32 akan boot (LCD tampil `SMART FARM Booting...`)

### Langkah 2 — Koneksi WiFi (Pertama Kali)

1. ESP32 buat hotspot **`SmartFarm-AP`** password **`12345678`**
2. Connect HP ke hotspot tersebut
3. Buka browser → `http://192.168.4.1`
4. Pilih WiFi rumah, masukkan password
5. ESP32 restart, LCD tampil IP address

### Langkah 3 — Aktivasi Telegram

1. Cari **@Bergarden_bot** di Telegram
2. Kirim `/start`
3. Bot akan membalas dengan daftar perintah
4. Sistem siap digunakan!

---

## 5. Mode Operasi: AUTO vs MANUAL

Sistem punya **2 mode** yang bisa berpindah otomatis:

### Mode AUTO (default)

- **Fuzzy Irrigation** menentukan Pompa 1
- **Water Level** menentukan Pompa 2
- **Suhu** menentukan Kipas
- **BH1750** menentukan kecerahan LED
- Semua otomatis berdasarkan sensor

### Mode MANUAL

- Aktif saat Anda kirim **perintah relay** (`/fan_on`, `/pump1_on`, dll)
- **Perintah manual menang** — relay langsung mengikuti keinginan Anda
- **Power Lock tetap berlaku** — pompa tidak boleh barengan dengan kipas
- Kembali ke AUTO dengan kirim `/auto`

### Contoh Perpindahan Mode

```
Kondisi AUTO: Fuzzy ingin Pompa1 ON
          ↓
Anda kirim /fan_on
          ↓
Mode MANUAL: Kipas ON, Pompa1 dipaksa OFF (power lock)
          ↓
Anda kirim /auto
          ↓
Mode AUTO: Kembali ke fuzzy
```

---

## 6. Panduan Perintah Telegram — Status & Info

### `/status`

**Untuk apa:** Menampilkan semua data sensor + status relay + fuzzy demand.

**Kapan pakai:** Cek kondisi lengkap sistem.

**Contoh output:**
```
📊 SMART FARM STATUS
━━━━━━━━━━━━━━━━━━
💡 Lux       : 320.5
🔆 Brightness: 60%
🌱 Soil      : 45.2% [NORMAL]
💧 Water     : 68.0% [NORMAL]
🌡 Temp      : 28.5 C
💨 Humidity  : 72.1%
━━━━━━━━━━━━━━━━━━
🧠 FUZZY IRRIGATION
Demand      : 25.3%
Active      : NO
━━━━━━━━━━━━━━━━━━
⚙ RELAY (Power Lock)
🌀 FAN   : OFF
💦 PUMP1 : OFF
💦 PUMP2 : OFF
🎛 MODE  : AUTO
🖥 LCD BL: ON (AUTO)
━━━━━━━━━━━━━━━━━━
WiFi: ONLINE
```

---

### `/debug`

**Untuk apa:** Info debug lengkap — WiFi state, sensor, fuzzy, flag manual, uptime, free heap.

**Kapan pakai:** Cek kenapa sistem berperilaku aneh, atau laporan bug.

**Contoh output:**
```
🔍 DEBUG INFO
WiFi state : ONLINE
BH1750 HW  : OK
Sensor ON  : YES
Soil V     : 2.150 V → NORMAL
Water %    : 68.0% → NORMAL
autoMode   : true
Fuzzy dmnd : 25.3%
LED PWM    : 153/255
--- MANUAL FLAGS ---
Fan   ovr: NO
Pump1 ovr: NO
Pump2 ovr: NO
Uptime     : 3600 s
Free heap  : 145000 B
```

---

### `/fuzzy`

**Untuk apa:** Lihat hasil fuzzy irrigation secara detail — demand, threshold, cooldown.

**Kapan pakai:** Cek kenapa pompa nyala/mati berdasarkan fuzzy.

**Contoh output:**
```
🧠 FUZZY IRRIGATION
━━━━━━━━━━━━━━━━━━
Soil      : 25.5%
Temp      : 31.2 C
Demand    : 65.3%
Threshold : 40.0%
Active    : YES
━━━━━━━━━━━━━━━━━━
Pump1 state: ON
Cooldown  : NO
```

**Cara baca:**
- `Demand ≥ Threshold (40%)` → `Active: YES` → Pompa akan nyala
- `Cooldown: 45s` → Pompa tidak bisa nyala (baru timeout 15 detik lalu)

---

### `/gpio`

**Untuk apa:** Cek level GPIO relay secara real-time (ON/OFF + status LOCKED).

**Kapan pakai:** Cek kenapa relay tidak "klik" meski perintah sudah dikirim.

**Contoh output:**
```
🔌 LEVEL GPIO RELAY
FAN   : OFF ⚠️LOCKED
PUMP1 : ON
PUMP2 : OFF
```

**Tanda `LOCKED`** = relay ingin ON tapi dipaksa OFF oleh Power Lock.

---

### `/sensor_status`

**Untuk apa:** Cek status sensor BH1750 — terpasang atau tidak, aktif atau tidak.

**Kapan pakai:** Cek kenapa auto-brightness LED tidak jalan.

**Contoh output:**
```
🔍 STATUS SENSOR BH1750
Hardware : ✅ TERPASANG
Enabled  : ✅ ON
Active   : ✅ AKTIF
```

**Arti:**
- `Hardware` → sensor terdeteksi saat boot
- `Enabled` → user tidak mematikannya
- `Active` → keduanya true (auto-brightness aktif)

---

### `/help`

**Untuk apa:** Daftar semua perintah yang tersedia.

**Kapan pakai:** Lupa perintah apa saja.

---

## 7. Panduan Perintah Telegram — Kontrol Relay

### `/fan_on` — Nyalakan Kipas

**Untuk apa:** Nyalakan kipas secara manual.

**Efek:**
- Kipas → ON
- Mode → MANUAL
- **Jika Pompa 1 atau Pompa 2 sedang ON** → Pompa dipaksa OFF (manual menang)

**Kapan pakai:** Suhu ruangan panas, ingin ventilasi.

**Contoh balasan:**
```
🌀 FAN → ON (MANUAL)
⚠️ Pompa dipaksa OFF (manual menang).
```

---

### `/fan_off` — Matikan Kipas

**Untuk apa:** Matikan kipas secara manual.

**Efek:**
- Kipas → OFF
- Mode → MANUAL

**Kapan pakai:** Suhu sudah normal, ingin hemat daya.

---

### `/pump1_on` — Nyalakan Pompa 1 (Penyiraman)

**Untuk apa:** Nyalakan Pompa 1 manual (akuarium → tanaman).

**Efek:**
- Pompa 1 → ON
- **Pompa 2 dipaksa OFF**
- **Kipas dipaksa OFF**
- Mode → MANUAL

**Kapan pakai:** Tanah kering, ingin siram tanaman langsung.

**Contoh balasan:**
```
💦 PUMP1 → ON (MANUAL)
⚠️ PUMP2 & FAN dipaksa OFF.
```

**Catatan:** Pompa 1 hanya nyala sampai Anda kirim `/pump1_off` atau `/auto` (tidak ada timeout di mode manual).

---

### `/pump1_off` — Matikan Pompa 1

**Untuk apa:** Matikan Pompa 1 manual.

**Efek:**
- Pompa 1 → OFF
- Mode → MANUAL

**Kapan pakai:** Sudah cukup menyiram.

---

### `/pump2_on` — Nyalakan Pompa 2 (Isi Akuarium)

**Untuk apa:** Nyalakan Pompa 2 manual (tandon → akuarium).

**Efek:**
- Pompa 2 → ON
- **Pompa 1 dipaksa OFF**
- **Kipas dipaksa OFF**
- Mode → MANUAL

**Kapan pakai:** Air akuarium rendah, ingin isi manual.

---

### `/pump2_off` — Matikan Pompa 2

**Untuk apa:** Matikan Pompa 2 manual.

**Efek:**
- Pompa 2 → OFF
- Mode → MANUAL

---

### `/auto` — Kembali ke Mode AUTO

**Untuk apa:** Aktifkan kembali fuzzy irrigation + auto control, reset semua manual override.

**Efek:**
- Mode → AUTO
- Semua manual override di-reset
- Fuzzy kembali menentukan Pompa 1
- Sensor kembali menentukan Pompa 2 dan Kipas

**Kapan pakai:** Selesai kontrol manual, ingin sistem jalan otomatis lagi.

**Contoh balasan:**
```
✅ Mode AUTO aktif (fuzzy irrigation).
Semua manual override di-reset.
```

---

## 8. Panduan Perintah Telegram — LED Strip

### `/led_on` — LED 100%

**Untuk apa:** Nyalakan LED strip pada kecerahan maksimal (100%).

**Efek:**
- LED brightness → 255/255 (100%)
- Mode → tetap (tidak mengubah auto/manual)

**Kapan pakai:** Butuh pencahayaan maksimal untuk tanaman.

---

### `/led_off` — LED 0%

**Untuk apa:** Matikan LED strip.

**Efek:**
- LED brightness → 0/255 (0%)
- Mode → tetap

**Kapan pakai:** Siang hari, hemat daya, atau tidak butuh lampu.

---

### `/led_set <0-100>` — Atur Kecerahan Custom

**Untuk apa:** Atur kecerahan LED sesuai persentase yang diinginkan.

**Format:** `/led_set 50` → LED 50%

**Rentang:** 0–100

**Efek:**
- LED brightness → sesuai persentase
- Mode → tetap

**Contoh balasan:**
```
🔆 LED Strip → 50%
```

**Kapan pakai:** Butuh kecerahan khusus (misal 30% untuk tanaman rempah).

---

### `/led_auto` — LED Auto via BH1750

**Untuk apa:** Kembalikan kontrol LED ke mode otomatis berdasarkan sensor cahaya.

**Efek:**
- LED brightness mengikuti BH1750
- Jika BH1750 tidak terpasang → balas error
- Jika sensor dimatikan (`/sensor_off`) → balas error

**Kapan pakai:** Ingin LED menyesuaikan cahaya ruangan otomatis.

**Contoh balasan (jika OK):**
```
🔆 LED Strip → AUTO (via BH1750)
```

**Contoh balasan (jika error):**
```
❌ BH1750 tidak terpasang. Gunakan /led_set <0-100>.
```

---

## 9. Panduan Perintah Telegram — LCD Backlight

### `/lcd_on` — Backlight LCD ON (Manual)

**Untuk apa:** Nyalakan backlight LCD secara manual.

**Efek:**
- Backlight → ON
- Mode backlight → MANUAL (tidak akan dimatikan otomatis)

**Kapan pakai:** Ingin melihat LCD di ruangan gelap.

---

### `/lcd_off` — Backlight LCD OFF (Manual)

**Untuk apa:** Matikan backlight LCD secara manual.

**Efek:**
- Backlight → OFF
- Mode backlight → MANUAL (tidak akan dinyalakan otomatis)
- **LCD masih menampilkan teks**, hanya tidak terlihat tanpa cahaya

**Kapan pakai:** Hemat daya, atau LCD terlalu silau di malam hari.

---

### `/lcd_auto` — Backlight LCD Auto via BH1750

**Untuk apa:** Kembalikan kontrol backlight ke mode otomatis.

**Efek:**
- Backlight ON jika lux < 50 (gelap)
- Backlight OFF jika lux > 200 (terang)
- Mode backlight → AUTO

**Kapan pakai:** Ingin backlight otomatis menyesuaikan cahaya ruangan.

---

## 10. Panduan Perintah Telegram — Sensor BH1750

### `/sensor_on` — Aktifkan Sensor BH1750

**Untuk apa:** Aktifkan kembali sensor cahaya BH1750 setelah dimatikan.

**Efek:**
- Sensor → AKTIF
- Auto-brightness LED → aktif kembali
- Backlight auto → aktif kembali

**Kapan pakai:** Setelah `/sensor_off`, ingin pakai sensor lagi.

**Contoh balasan (jika OK):**
```
▶️ BH1750 DIAKTIFKAN

LED Strip → auto via lux
LCD backlight → auto via lux
```

**Contoh balasan (jika hardware tidak ada):**
```
❌ BH1750 tidak terpasang — tidak bisa diaktifkan.
Cek wiring SDA/SCL & 3.3V.
```

---

### `/sensor_off` — Nonaktifkan Sensor BH1750

**Untuk apa:** Matikan sensor BH1750 dari software (tanpa cabut kabel).

**Efek:**
- Sensor → NON-AKTIF
- Auto-brightness LED → **tidak jalan** (LED manual via `/led_set`)
- Backlight auto → **tidak jalan** (default ON)

**Kapan pakai:**
- Sensor rusak/error, tapi masih terpasang
- Ingin LED manual tanpa auto-brightness
- Sensor tidak terpasang, ingin mematikan pembacaan

**Contoh balasan:**
```
⏸ BH1750 DIMATIKAN

LED Strip → manual (/led_set)
LCD backlight → default ON
Ketik /sensor_on untuk aktifkan lagi.
```

---

### `/sensor_status` — Cek Status Sensor

**Untuk apa:** Cek status sensor — terpasang, enabled, active.

**Kapan pakai:** Cek kenapa auto-brightness tidak jalan.

**Contoh output:**
```
🔍 STATUS SENSOR BH1750
Hardware : ✅ TERPASANG
Enabled  : ✅ ON
Active   : ✅ AKTIF
```

**Cara baca:**

| Hardware | Enabled | Active | Arti |
|----------|---------|--------|------|
| ✅ | ✅ | ✅ | Sensor jalan normal |
| ✅ | ⏸ | ❌ | User matikan sensor |
| ❌ | ✅ | ❌ | Sensor tidak terpasang |
| ❌ | ⏸ | ❌ | Sensor tidak ada + dimatikan |

---

## 11. Panduan Perintah Telegram — Fuzzy Irrigation

### `/fuzzy`

**Untuk apa:** Lihat hasil perhitungan fuzzy irrigation — demand, threshold, cooldown.

**Kapan pakai:** Cek kenapa pompa nyala/mati.

**Contoh output:**
```
🧠 FUZZY IRRIGATION
━━━━━━━━━━━━━━━━━━
Soil      : 25.5%
Temp      : 31.2 C
Demand    : 65.3%
Threshold : 40.0%
Active    : YES
━━━━━━━━━━━━━━━━━━
Pump1 state: ON
Cooldown  : NO
```

**Cara baca:**

| Nilai | Arti |
|-------|------|
| `Demand` | Hasil fuzzy 0–100% |
| `Threshold` | Batas minimal untuk pompa nyala (40%) |
| `Active: YES` | Demand ≥ threshold → pompa akan nyala (di mode AUTO) |
| `Active: NO` | Demand < threshold → pompa OFF |
| `Pump1 state: ON` | Status aktual pompa saat ini |
| `Cooldown: NO` | Pompa boleh nyala |
| `Cooldown: 45s` | Pompa tidak boleh nyala 45 detik lagi |

**Fuzzy Rule Base (ringkas):**

| Tanah | Suhu | Hasil |
|-------|------|-------|
| Kering | Dingin | Sedang (50%) |
| Kering | Normal | Tinggi (75%) |
| Kering | Panas | Sangat Tinggi (100%) |
| Normal | Dingin | OFF (0%) |
| Normal | Normal | Rendah (25%) |
| Normal | Panas | Sedang (50%) |
| Basah | Semua | OFF (0%) |

---

## 12. Panduan Perintah Telegram — Debug

### `/relaytest` — Tes Semua Relay

**Untuk apa:** Tes semua relay (Fan, Pump1, Pump2) ON 2 detik lalu OFF.

**Efek:**
- Semua relay → ON 2 detik
- Lalu semua relay → OFF
- Mode → tetap

**Kapan pakai:** Cek hardware relay — apakah "klik" atau tidak.

**Contoh balasan:**
```
🔧 RELAY TEST: semua ON 2 detik...
✅ RELAY TEST selesai.
```

**Cara cek:** Dengar suara "klik" pada modul relay saat perintah dikirim. Jika tidak ada klik → cek VCC relay (harus 5V) atau polaritas.

---

## 13. Aturan Keamanan (Power Lock)

Sistem punya **power lock** yang mencegah beban listrik berlebih:

### Aturan 1 — Pompa Tidak Boleh Barengan

❌ Pompa 1 + Pompa 2 **tidak bisa** ON bersamaan
✅ Jika keduanya ingin ON, yang **lebih lama running** diprioritaskan
⚠️ Yang lain ditandai `LOCKED`

### Aturan 2 — Pompa + Kipas Tidak Boleh Barengan

❌ Pompa (1 atau 2) + Kipas **tidak bisa** ON bersamaan
✅ Pompa **diprioritaskan**, Kipas dipaksa OFF
⚠️ Kipas ditandai `LOCKED`

### Aturan 3 — LED Strip Bebas

✅ LED Strip boleh ON barengan dengan apapun
✅ Tidak ada lock untuk LED

### Aturan 4 — Manual Menang

✅ Jika user kirim `/fan_on` saat Pompa ON → **Pompa OFF, Fan ON**
✅ Manual selalu menang atas auto
✅ Kirim `/auto` untuk kembali ke otomatis

### Contoh Skenario

| Skenario | Hasil |
|----------|-------|
| User `/pump1_on` saat `/fan_on` | Pump1 ON, Fan OFF |
| User `/fan_on` saat fuzzy ingin Pump1 ON | Fan ON, Pump1 OFF |
| User `/pump1_on` + `/pump2_on` | Pump1 ON, Pump2 OFF |
| Auto: Soil kering + suhu panas | Pump1 ON, Fan OFF (pompa prioritas) |
| Auto: Soil kering + suhu panas + Pompa sudah timeout | Fan ON, Pump1 OFF (cooldown) |

---

## 14. Tips Penggunaan

### Tip 1 — Cek Status Sebelum Kontrol

Sebelum kirim perintah relay, cek dulu `/status` untuk tahu kondisi sistem.

### Tip 2 — Pahami LOCKED

Jika relay tidak "klik" meski sudah dikirim perintah, cek `/gpio` — mungkin ada tanda `⚠️LOCKED`.

### Tip 3 — Cooldown Pompa

Setelah pompa timeout 30 detik, sistem cooldown 60 detik. Pompa tidak bisa nyala lagi selama 60 detik meski Anda kirim `/pump1_on` (di mode AUTO).

**Solusi:** Kirim `/auto` dulu, atau tunggu 60 detik.

### Tip 4 — Manual Mode vs AUTO

- **Manual**: Kirim perintah relay → mode MANUAL (perintah manual menang)
- **AUTO**: Kirim `/auto` → mode AUTO (fuzzy + sensor)
- Jangan lupa kirim `/auto` setelah selesai kontrol manual

### Tip 5 — Hemat Daya

- Matikan LED strip di siang hari (`/led_off` atau `/led_auto`)
- Matikan backlight LCD jika tidak perlu (`/lcd_off`)
- Matikan sensor BH1750 jika tidak dipakai (`/sensor_off`)

### Tip 6 — Cek Fuzzy

Jika pompa tidak nyala padahal tanah kering, cek `/fuzzy`:
- Apakah `Demand ≥ 40%`?
- Apakah `Active: YES`?
- Apakah ada `Cooldown`?

### Tip 7 — Pesan Telegram

Gunakan **aplikasi Telegram** untuk melihat balasan bot. CMD (`curl`) hanya untuk **mengirim** perintah, bukan untuk melihat balasan.

---

## 15. Troubleshooting Cepat

| Masalah | Cek | Solusi |
|---------|-----|--------|
| Pompa tidak nyala | `/fuzzy` → Demand < 40% | Tunggu tanah lebih kering, atau kirim `/pump1_on` |
| Pompa tidak nyala | `/gpio` → LOCKED | Pompa lain sedang ON, atau cooldown aktif |
| Pompa tidak nyala | `/status` → MODE: MANUAL | Kirim `/auto` untuk kembali ke AUTO |
| Kipas tidak nyala | `/gpio` → LOCKED | Pompa sedang ON — matikan pompa dulu |
| LED tidak nyala | `/status` → LED PWM: 0 | Kirim `/led_on` atau `/led_set 100` |
| LED tidak auto | `/sensor_status` → Active: ❌ | Kirim `/sensor_on`, atau cek hardware BH1750 |
| Backlight tidak auto | `/status` → LCD BL: MANUAL | Kirim `/lcd_auto` |
| Bot tidak membalas | LCD `ONLINE`? | Cek WiFi, cek bot token |
| Bot tidak membalas | LCD `AP_MODE`? | ESP32 belum connect WiFi —配网 ulang |
| Sensor BH1750 error | `/sensor_status` → Hardware: ❌ | Cek wiring SDA/SCL, VCC 3.3V |

---

## 16. FAQ

### Q: Kenapa pompa tidak nyala padahal tanah kering?

**A:** Cek 3 hal:
1. `/fuzzy` — apakah `Demand ≥ 40%`?
2. `/gpio` — apakah ada `LOCKED`?
3. `/status` — apakah `MODE: AUTO`?

### Q: Bagaimana cara mematikan sistem sepenuhnya?

**A:** Nyalakan **main switch** pada pack baterai ke posisi OFF. ESP32 akan mati total. Untuk menyalakan lagi, switch ke ON.

### Q: Kenapa LED strip tidak nyala saat malam?

**A:** Cek:
1. `/status` → LED PWM: 0?
2. `/sensor_status` → Active: ❌?
3. Kirim `/led_on` untuk paksa nyala

### Q: Berapa lama pompa boleh nyala?

**A:**
- **Mode AUTO**: maksimal 30 detik, lalu cooldown 60 detik
- **Mode MANUAL**: tidak ada timeout (nyala sampai Anda matikan)

### Q: Kenapa kipas mati tiba-tiba?

**A:** Kemungkinan:
- Pompa baru saja nyala (power lock) → kipas dipaksa OFF
- Cek `/status` untuk tanda `LOCKED`

### Q: Bagaimana cara mematikan bot Telegram?

**A:** Tidak bisa dimatikan dari jarak jauh. Bot hanya aktif saat WiFi ONLINE. Jika ingin bot tidak membalas, matikan WiFi (nyalakan mode AP) atau matikan main switch.

### Q: Kenapa balasan bot lambat?

**A:** Bot polling setiap 2 detik. Jadi balasan bisa muncul dalam 2–4 detik. Status otomatis push setiap 30 detik.

### Q: Bisa kontrol dari CMD?

**A:** Ya, dengan `curl`. Contoh:
```cmd
curl -s -X POST "https://api.telegram.org/bot9056996576:AAF29c5psSq-pXx8NhOkMThEhkjXvBvg7aA/sendMessage" -d "chat_id=6915327822&text=/fan_on"
```
Atau pakai file `farm.bat` (lebih praktis).

### Q: Bagaimana cara reset WiFi?

**A:** Hapus kredensial lewat WiFiManager. Caranya: matikan ESP32, nyalakan sambil tahan tombol BOOT (atau sesuai prosedur WiFiManager). ESP32 akan buat hotspot `SmartFarm-AP` lagi.

### Q: Kenapa `/led_set 50` tidak berfungsi?

**A:** Jika pakai `curl`, spasi harus di-encode: `/led_set%2050`. Jika pakai Telegram app, langsung ketik `/led_set 50`.

### Q: Apakah bisa tambah perintah baru?

**A:** Bisa, tapi harus edit kode di `handleTelegramMessage()` dan upload ulang. Tidak bisa via Telegram.

---

## Ringkasan Perintah Cepat

| Kategori | Perintah | Fungsi |
|----------|----------|--------|
| **Status** | `/status` | Semua data |
| | `/debug` | Debug lengkap |
| | `/fuzzy` | Hasil fuzzy |
| | `/gpio` | Level GPIO relay |
| | `/sensor_status` | Status BH1750 |
| | `/help` | Bantuan |
| **Mode** | `/auto` | Kembali ke AUTO |
| **Relay** | `/fan_on` `/fan_off` | Kipas |
| | `/pump1_on` `/pump1_off` | Pompa 1 (siram) |
| | `/pump2_on` `/pump2_off` | Pompa 2 (isi air) |
| **LED** | `/led_on` `/led_off` | LED 100% / 0% |
| | `/led_set <0-100>` | LED custom |
| | `/led_auto` | LED auto BH1750 |
| **LCD** | `/lcd_on` `/lcd_off` | Backlight manual |
| | `/lcd_auto` | Backlight auto |
| **Sensor** | `/sensor_on` `/sensor_off` | BH1750 on/off |
| | `/sensor_status` | Cek status |
| **Debug** | `/relaytest` | Tes semua relay |

---

**📖 Buku Manual ini adalah referensi lengkap untuk operasional SMART FARM.**

**Versi:** 2.0
**Terakhir diperbarui:** 30 Desember 2026
**Untuk pertanyaan lebih lanjut:** lihat README.md atau hubungi developer.
