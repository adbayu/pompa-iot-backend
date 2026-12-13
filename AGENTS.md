# Instruksi agent

Sebelum menulis atau mengubah kode backend, baca berurutan:

1. `docs/01-hardware.md`
2. `docs/02-firmware-protocol.md`
3. `docs/03-backend-requirements.md`
4. `docs/04-reference-demo.md`
5. `firmware/pompa_relay/pompa_relay.ino` (sumber kebenaran protokol)

Aturan:

- Jangan mengubah firmware kecuali diminta.
- Patuhi bagian **Keselamatan** di `docs/03-backend-requirements.md`.
- Tanyakan **Keputusan terbuka** di `docs/03` ke pemilik proyek sebelum memutuskan sendiri.
- Hardware sungguhan bisa tersambung: jangan kirim `on` ke ESP32 saat pengujian kecuali diminta,
  dan selalu akhiri pengujian dengan pompa `off`.
- Kalau protokol/perilaku berubah, perbarui `docs/` di commit yang sama.
