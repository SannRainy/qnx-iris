# Menjalankan IRIS di VM lab

Dari root repo di macOS, siapkan image sekali. Langkah ini memerlukan Docker Desktop, image lokal `qnx-host`, dan QNX SDP di volume `qnx-home`. Untuk menjalankan image yang sudah siap, cukup sediakan `qemu-system-x86_64` dan `expect` di `PATH`.

```sh
./lab/qnx/run-iris.sh --prepare
./lab/qnx/run-iris.sh
```

Launcher menunggu QNX selesai boot, menyiapkan environment serial, menjalankan `iris-analyzerd`, dan membuka dashboard. Tidak ada rebuild saat boot dan tidak perlu mengatur `out`, `PATH`, atau `TERM` sendiri. Tekan `q` untuk kembali ke shell QNX. Ketik `iris` untuk membuka dashboard lagi, atau `shutdown` untuk menutup VM dengan aman.

Recorder tidak berjalan otomatis. Untuk mengambil capture, keluar dari dashboard dan ikuti [panduan recorder](recorder.md). Gunakan spool `/data/iris-state/spool` agar daemon launcher mengimpornya.

## Disk lab

- Lokasi default: `${XDG_STATE_HOME:-$HOME/.local/state}/iris/qnx-lab`. Set `IRIS_LAB_DIR` jika ingin lokasi lain di luar repo.
- Boot biasa menggunakan `disk.raw`, yang dibuat dari image dasar pada boot pertama. Insiden tetap tersedia saat VM dijalankan ulang.
- `./lab/qnx/run-iris.sh --snapshot` boot dari image dasar yang bersih. Mode ini tidak memakai disk persisten dan membuang perubahan saat keluar.
- `--prepare` menolak menimpa lab yang sudah ada. Untuk menguji image baru, pilih `IRIS_LAB_DIR` baru agar disk dan capture lama tetap utuh. Migrasi capture antar-image belum otomatis.
- Jika dashboard tidak terbuka, periksa `tail /tmp/iris-analysis.log` di QNX. Jika QNX gagal shutdown, `Ctrl+A` lalu `X` keluar paksa dari QEMU; utamakan `shutdown` untuk disk persisten.

## Verifikasi

Dari root repo, smoke test ini memakai image yang sudah dibangun dan membuat disk persisten sendiri di direktori sementara. Test tidak menulis ke disk kerja pengguna.

```sh
expect lab/qnx/test-launcher.exp "${IRIS_LAB_DIR:-${XDG_STATE_HOME:-$HOME/.local/state}/iris/qnx-lab}/image"
```

Test memeriksa dashboard otomatis, recorder yang tidak autostart, capture manual, ID dan SHA-256 yang sama setelah restart, serta boot `--snapshot` tanpa insiden sebelumnya.
