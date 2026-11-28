# Instruksi agen untuk IRIS

Panduan ini berlaku di seluruh repositori. Mulai dengan membaca [progres](docs/CONTEXT.md), memilih butir yang relevan di [checklist](docs/TASKS.md), dan mencocokkan detailnya dengan [spesifikasi pengembangan](docs/development.md). Periksa berkas aktual sebelum mengandalkan path atau perintah dalam rancangan.

## Saat mengubah kode

- Gunakan C++17 untuk komponen IRIS. Pisahkan logika domain yang bisa diuji pada host dari adapter QNX. Hubungkan ncurses ke TUI, libtraceparser ke parser, dan SQLite ke lapisan analisis. Gunakan sysroot target saat cross-build.
- Pertahankan satu pemilik trace native. Tempatkan pekerjaan database, ekspor yang dapat memblokir, dan analisis di luar jalur kritis workload. Batasi antrean, ukuran pesan, waktu tunggu, dan penggunaan disk. Catat drop atau gap ketika kapasitas habis.
- Simpan identitas sumber setiap event. Pertahankan clock domain, sequence, CPU, dan instance proses/thread. Tampilkan ambiguitas bila bukti korelasi kurang. Setiap temuan turunan harus dapat ditelusuri ke event sumber dan versi algoritme.
- Gunakan satu thread untuk ncurses. Jalankan IPC pada worker dengan timeout dan pulihkan terminal saat keluar. CLI dan TUI memakai antarmuka layanan yang sama.
- Batasi kontrol lokal sesuai identitas dan peran. Validasi panjang pesan, isi manifest, checksum, ukuran, dan path anggota bundle. Capture payload IPC dan core dump dinonaktifkan secara default. Simpan SDK, image berlisensi, dan kredensial di luar repo.
- Jalankan scenario replay hanya di VM lab terisolasi dengan skenario yang diizinkan. Pertahankan operasi offline untuk rules dan laporan.

## Verifikasi dan serah terima

Untuk logika portable, jalankan pengujian host yang relevan setelah scaffold tersedia. Untuk perubahan SAT, native IPC, atau terminal, uji pada image QNX yang sesuai dan catat build SDP. Ukur overhead dan jitter pada hardware sebelum mengklaim kinerja real-time. Rujuk lapisan uji dan budget di bagian 14 [spesifikasi](docs/development.md).

Centang tugas setelah kriteria penerimaannya diperiksa. Saat progres berubah, perbarui [CONTEXT.md](docs/CONTEXT.md) dengan apa yang diuji, lingkungan, hasil atau lokasi bukti, dan pekerjaan tersisa. Tandai perintah yang belum tersedia sebagai rencana.
