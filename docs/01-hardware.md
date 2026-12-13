# 01 — Hardware

Sistem: satu ESP32 mengendalikan satu modul relay yang memutus/menyambung listrik pompa air.

```
[Backend / laptop] --USB serial--> [ESP32 DevKit] --GPIO26--> [Modul relay 1CH] --COM/NO--> [Pompa]
```

## ESP32

| Item | Nilai |
|---|---|
| Board | ESP32 DevKit (ESP32-WROOM), FQBN `esp32:esp32:esp32` ("ESP32 Dev Module") |
| Chip USB-serial | **CH340** (`USB\VID_1A86&PID_7523`) |
| Port di laptop dev | `COM6` (Windows; bisa berubah per laptop/port USB) |
| Baud rate | `115200` |
| Core Arduino | esp32 4.0.0 |

Pin yang dipakai:

| Pin | Fungsi |
|---|---|
| GPIO26 | Output ke pin `IN` modul relay |
| GPIO2 | LED onboard, menyala = pompa ON |
| GPIO0 | Tombol BOOT, dipakai sebagai toggle manual pompa |

WiFi: ESP32 tersambung ke SSID di `secrets.h`; kalau gagal menyalakan hotspot
"ALAT BELUM CONNECT". Detail di [02-firmware-protocol.md](02-firmware-protocol.md#wifi).

## Modul relay

- Modul relay 1 channel 5V, optocoupler, kontak 10A.
- Dibeli sebagai varian **"Active High"** (listing: "Relay Module 1 Channel 5V Optocoupler 10A Active High Low").
- **Perilaku yang teramati: aktif LOW.** Saat firmware disetel aktif HIGH, LED D1 menyala ketika
  status "OFF". Firmware karena itu disetel `RELAY_ACTIVE_LOW = true`.
- **Belum dikonfirmasi.** Kemungkinan ada jumper H/L di posisi L, atau barang yang dikirim beda varian.
  Cara konfirmasi: cabut IN dari GPIO26, sambung IN ke GND lalu ke 3V3; yang membuat relay klik
  adalah level aktifnya.
- LED **D1** di modul = indikator kumparan relay aktif (COM tersambung ke NO).

> Konsekuensi untuk backend: level aktif relay **sepenuhnya urusan firmware**. Backend hanya
> berbicara `on`/`off`; jangan pernah membuat logika yang membalik level di sisi backend.

## Wiring

| Modul relay | ESP32 |
|---|---|
| VCC | VIN / 5V |
| GND | GND |
| IN | GPIO26 |

Sisi beban (listrik pompa): lewat terminal **COM** dan **NO** (normally open), supaya pompa
**mati** saat ESP32 mati, reset, atau kehilangan daya. Urutan terminal umumnya `NO – COM – NC`
(COM di tengah); cek label di PCB atau tes continuity: saat relay tidak aktif, COM–NC tersambung
dan COM–NO putus.

## Catatan troubleshooting yang sudah terjadi

- ESP32 pernah terbaca sebagai `Unknown USB Device (Device Descriptor Request Failed)` (error 43)
  dan tidak muncul port COM. Penyebab: kabel/port USB. Setelah diganti, muncul `USB-SERIAL CH340 (COM6)`.
