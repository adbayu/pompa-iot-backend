# 02 — Firmware & protokol serial

Sumber firmware: [`firmware/pompa_relay/pompa_relay.ino`](../firmware/pompa_relay/pompa_relay.ino).

## Prinsip desain

Firmware **sengaja bodoh**: hanya menyalakan/mematikan relay dan melaporkan statusnya.
Semua fitur (timer, jadwal, durasi maksimum, otomasi sensor, riwayat) dibuat di **backend**.
Jangan menambah logika bisnis ke firmware tanpa diminta.

## Transport

- USB serial, `115200` baud, 8N1.
- Setiap perintah adalah teks ASCII diakhiri `\n`. Firmware memakai `readStringUntil('\n')`
  (timeout default 1 detik), jadi **newline wajib**.
- Perintah tidak peka huruf besar/kecil; spasi di awal/akhir diabaikan.

## Perintah (backend → ESP32)

| Perintah | Efek |
|---|---|
| `on` | Pompa ON |
| `off` | Pompa OFF |
| `toggle` | Membalik status |
| `status` | Minta status sekarang, tidak mengubah apa pun |
| `wifi` | Minta status WiFi (balasan `[WIFI] ...`) |

## Pesan (ESP32 → backend)

| Pesan | Kapan |
|---|---|
| `[POMPA] ON (<sumber>)` / `[POMPA] OFF (<sumber>)` | Setiap kali status di-set (termasuk set ke nilai yang sama) |
| `[STATUS] ON` / `[STATUS] OFF` | Balasan perintah `status` |
| `[ERR] perintah: on \| off \| toggle \| status \| wifi` | Perintah tidak dikenal |
| `[WIFI] MENCOBA <ssid>` | Mulai mencoba satu SSID |
| `[WIFI] GAGAL <ssid>` | SSID itu tidak tersambung dalam 12 detik |
| `[WIFI] TERHUBUNG <ssid> <ip> rssi=<dBm>` | Tersambung (juga balasan `wifi`) |
| `[WIFI] HOTSPOT "ALAT BELUM CONNECT" 192.168.4.1` | Semua SSID gagal, hotspot cadangan menyala |
| `[WIFI] HOTSPOT MATI` | Hotspot dimatikan karena sudah tersambung |
| `[WIFI] TERPUTUS` | Koneksi WiFi hilang; mulai mencoba ulang dari SSID pertama |

## WiFi

- Daftar SSID ada di `firmware/pompa_relay/secrets.h` (**tidak di-commit**, ada di `.gitignore`).
  Salin dari `secrets.example.h` lalu isi; tanpa file ini firmware tidak bisa di-compile.
  Minta kredensialnya ke pemilik proyek, jangan ditulis di docs/commit.
- Urutan: SSID lapangan dulu, lalu SSID testing. Timeout 12 detik per SSID.
- Kalau semua gagal: hotspot terbuka **"ALAT BELUM CONNECT"** (IP `192.168.4.1`), lalu coba ulang
  semua SSID tiap 30 detik. Saat tersambung, hotspot dimatikan.
- Proses WiFi tidak memblokir: perintah serial dan tombol tetap jalan selama mencoba/hotspot.
- **Belum ada API lewat jaringan.** WiFi baru sebatas tersambung; kontrol pompa masih lewat serial.
- Hasil uji: `@adbayu` kadang gagal di percobaan pertama setelah boot, lalu berhasil di percobaan
  ulang berikutnya. Hotspot cadangan terlihat dari laptop saat semua SSID dibuat gagal.

Nilai `<sumber>`:

- `boot` — ESP32 baru menyala/reset; selalu OFF.
- `serial` — karena perintah serial.
- `tombol` — tombol BOOT ditekan di lokasi (perubahan **di luar kendali backend**).

Regex yang dipakai demo:

```python
RE_EVENT  = re.compile(r"\[POMPA\] (ON|OFF) \((.+)\)")
RE_STATUS = re.compile(r"\[STATUS\] (ON|OFF)")
```

## Perilaku penting

1. **Boot = OFF.** Level OFF dipasang sebelum pin jadi output, jadi relay tidak klik saat boot.
   Backend harus mengasumsikan status kembali OFF setiap melihat `[POMPA] OFF (boot)`.
2. **Ada sampah di awal boot.** ROM ESP32 mencetak log boot (`ets Jul 29 2019...`, `rst:0x1...`)
   dan kadang byte non-UTF8. Backend harus mengabaikan baris yang tidak cocok regex dan decode
   dengan `errors="replace"`.
3. **Membuka port bisa me-reset ESP32.** Garis DTR/RTS terhubung ke EN/GPIO0. Set `dtr=False`,
   `rts=False` **sebelum** `open()` (lihat demo), kalau tidak setiap backend restart = ESP32 reset
   = pompa mati.
4. **Satu port, satu pemilik.** Saat backend memegang COM port, Arduino IDE/Serial Monitor/upload
   tidak bisa dipakai, dan sebaliknya. Backend perlu menangani port sibuk/hilang dan reconnect.
5. **Tidak ada pengaman di firmware.** Tidak ada auto-off. Kalau backend crash atau USB tercabut
   saat pompa ON, **pompa tetap menyala** sampai reset atau tombol BOOT ditekan.
   Lihat [03-backend-requirements.md](03-backend-requirements.md) bagian keselamatan.
6. Tidak ada ID perintah/ack; korelasi balasan dilakukan dengan membaca `[POMPA]`/`[STATUS]` berikutnya.

## Flash / upload firmware

Pastikan `firmware/pompa_relay/secrets.h` sudah ada (lihat bagian WiFi).

```powershell
arduino-cli compile --fqbn esp32:esp32:esp32 firmware/pompa_relay
arduino-cli upload  -p COM6 --fqbn esp32:esp32:esp32 firmware/pompa_relay
```

Tutup backend dulu sebelum upload (port harus bebas). Kalau macet di `Connecting....`, tahan tombol BOOT.

## Contoh sesi nyata (terekam saat pengujian)

```
[POMPA] OFF (boot)
> status
[STATUS] OFF
> on
[POMPA] ON (serial)
> off
[POMPA] OFF (serial)
```
