# 04 — Demo referensi

Folder [`reference/demo-serial-web/`](../reference/demo-serial-web/) berisi demo yang sudah
diuji end-to-end dengan hardware asli (klik Nyalakan/Matikan di browser → relay berubah,
status kembali dari ESP32).

- `server.py` — Python stdlib `http.server` + `pyserial`. Thread pembaca serial, polling
  `status` tiap 2 detik, auto-reconnect, endpoint `/api/status` dan `/api/pump`.
- `static/index.html` — satu halaman: status ON/OFF, lama menyala, tombol, riwayat.

Menjalankan:

```powershell
pip install pyserial
python reference/demo-serial-web/server.py --port COM6 --http 8080
```

Buka http://127.0.0.1:8080.

## Yang boleh ditiru

- Cara membuka port tanpa me-reset ESP32 (`dtr`/`rts` = False sebelum `open()`).
- Parsing dengan regex + abaikan baris lain.
- Status dibangun dari pesan ESP32.

## Keterbatasan demo (jangan dibawa ke backend sungguhan)

- Status & riwayat hanya di memori; hilang saat restart.
- Tidak ada timer, jadwal, batas maksimum, atau shutdown bersih.
- Tidak ada auth; bind ke `127.0.0.1` saja.
- `POST /api/pump` menunggu balasan dengan `sleep` tetap, bukan menunggu event.
- Satu ESP32, port di-hardcode lewat argumen.
