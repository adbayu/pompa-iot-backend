# 03 — Kebutuhan backend

Dokumen ini menjelaskan apa yang harus dibangun. Pilihan bahasa/framework bebas kecuali
disebutkan oleh pemilik proyek; demo referensi memakai Python + `pyserial`.

## Tanggung jawab backend

1. **Pemilik tunggal koneksi serial** ke ESP32 (lihat aturan port di 02).
2. **Sumber kebenaran status** yang ditampilkan ke frontend, dibangun dari pesan ESP32 —
   bukan dari perintah yang dikirim. Status baru dianggap berubah setelah `[POMPA] ...` diterima.
3. **API** untuk frontend/klien lain.
4. **Semua fitur** di atas on/off: timer, jadwal, durasi maksimum, riwayat, dll.

## Model status minimum

| Field | Arti |
|---|---|
| `connected` | Port serial terbuka dan terbaca |
| `pump` | `true` / `false` / `null` (tidak diketahui, mis. belum ada balasan atau koneksi putus) |
| `on_since` / `on_seconds` | Dihitung backend sejak `[POMPA] ON` pertama |
| `last_source` | `boot` / `serial` / `tombol` dari pesan terakhir |
| riwayat | Daftar event dengan waktu (backend), sumber, dan aksi |

Saat koneksi putus atau baru tersambung: set `pump = null`, lalu kirim `status`.

## API minimum (kontrak demo, boleh diperluas)

| Method | Path | Body | Hasil |
|---|---|---|---|
| GET | `/api/status` | — | objek status |
| POST | `/api/pump` | `{"action": "on" \| "off" \| "toggle"}` | status setelah ESP32 membalas; `503` kalau ESP32 tidak terhubung; `400` kalau action salah |

## Fitur yang direncanakan

- **Timer**: nyalakan selama N menit lalu matikan otomatis.
- **Jadwal**: on/off pada jam tertentu (harian / hari tertentu).
- **Durasi maksimum**: batas aman berapa lama pompa boleh menyala, apa pun sumbernya.
- **Riwayat** yang persisten (DB/berkas), bukan hanya di memori.
- Nanti mungkin: banyak pompa/ESP32, koneksi WiFi/MQTT menggantikan USB, otomasi dari sensor
  (proyek ini bagian dari sistem budidaya ikan/tanaman — pompa untuk sirkulasi air).

## Keselamatan (wajib)

Firmware tidak punya auto-off, jadi backend yang menanggung keselamatan:

- **Selalu ada batas maksimum** durasi ON, termasuk saat pompa dinyalakan lewat tombol fisik.
- **Shutdown bersih**: saat backend berhenti normal, kirim `off` sebelum menutup port
  (kecuali ada keputusan eksplisit untuk membiarkan pompa jalan).
- **Restart backend tidak boleh mengubah status pompa** (jangan reset ESP32 — lihat DTR/RTS di 02).
- Timer/jadwal yang tertunda harus selamat dari restart backend (simpan, lalu evaluasi ulang
  saat start) atau dibatalkan dengan aman — putuskan dan dokumentasikan.
- Kalau ESP32 terputus saat pompa ON, tampilkan peringatan jelas: status fisik tidak diketahui.

## Keputusan terbuka (tanyakan pemilik proyek)

- Bahasa/framework backend dan database.
- Apakah perlu auth (siapa boleh menyalakan pompa).
- Nilai batas maksimum durasi ON.
- Tetap USB serial, atau pindah ke WiFi (HTTP/MQTT) di ESP32. ESP32 sudah bisa tersambung WiFi
  (lihat 02), tapi belum punya API jaringan — perlu perubahan firmware.
- Apakah perlu watchdog di firmware (auto-off kalau tidak ada heartbeat dari backend) —
  ini satu-satunya pengaman bila laptop/backend mati total; memerlukan perubahan firmware.
