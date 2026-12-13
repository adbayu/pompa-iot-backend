# Pompa IoT — Backend

Backend untuk mengendalikan pompa air lewat ESP32 + modul relay. ESP32 hanya melakukan on/off;
semua fitur (timer, jadwal, batas durasi, riwayat) dibangun di backend ini.

> ## ⚠️ Untuk AI agent / developer: baca dokumentasi dulu
>
> **Sebelum menulis kode backend apa pun, baca semua file di [`docs/`](docs/) secara berurutan:**
>
> 1. [`docs/01-hardware.md`](docs/01-hardware.md) — ESP32, modul relay, wiring, status level aktif relay
> 2. [`docs/02-firmware-protocol.md`](docs/02-firmware-protocol.md) — protokol serial, perintah & pesan, jebakan (reset DTR, port tunggal)
> 3. [`docs/03-backend-requirements.md`](docs/03-backend-requirements.md) — yang harus dibangun, aturan keselamatan, keputusan terbuka
> 4. [`docs/04-reference-demo.md`](docs/04-reference-demo.md) — demo yang sudah teruji dan keterbatasannya
>
> Lalu baca [`firmware/pompa_relay/pompa_relay.ino`](firmware/pompa_relay/pompa_relay.ino) — itu sumber
> kebenaran protokol. Kalau dokumen dan firmware berbeda, firmware yang benar; perbarui dokumennya.
>
> Aturan:
> - Jangan mengubah firmware kecuali diminta. Backend menyesuaikan diri dengan protokolnya.
> - Ikuti bagian **Keselamatan** di `docs/03` — firmware tidak punya auto-off.
> - Tanyakan **Keputusan terbuka** di `docs/03` ke pemilik proyek sebelum memilih sendiri.

## Struktur

```
docs/                       Dokumentasi IoT (baca dulu)
firmware/pompa_relay/       Firmware ESP32 yang sedang terpasang
reference/demo-serial-web/  Demo backend+frontend minimal yang sudah teruji
```

Backend sungguhan belum dibuat — itu pekerjaan berikutnya.

## Mulai cepat (demo)

```powershell
pip install pyserial
python reference/demo-serial-web/server.py --port COM6 --http 8080
```

Buka http://127.0.0.1:8080.
