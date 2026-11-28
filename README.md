# Incident Reconstruction & Inspection System | IRIS

IRIS dirancang untuk membantu engineer QNX menjawab apa yang terjadi sesaat sebelum sebuah proses gagal. Recorder menyimpan trace kernel di sekitar insiden. Dari terminal, engineer dapat memilih insiden, mengikuti perubahan state thread dan pertukaran IPC, lalu memeriksa rekaman asli yang mendukung setiap temuan.

**Status proyek.** Spesifikasi v0.2.0 menargetkan QNX SDP 8.0 pada QEMU x86_64. Guest QNX 8.0.0 telah menjalankan probe platform, SQLite, IPC, dan ncurses. Capture native berhasil dibaca kembali oleh libtraceparser dan traceprinter. Recorder lokal tersedia untuk capture ring, trigger manual/crash, dan penyegelan bukti. Daemon analisis mengimpor insiden ke SQLite dan menyediakan health melalui IPC lokal. Parser mengekspor event beserta provenance ke NDJSON. TUI dan CLI operator berada di tahap berikutnya. [Progres pengembangan](docs/CONTEXT.md)

## Menyiapkan lingkungan QNX

Langkah build, smoke test, dan capture fixture tersedia di [panduan validasi platform](docs/runbooks/platform-validation.md).

1. Pada host pengembangan, siapkan SDP 8.0 berlisensi dan paket target x86_64. Aktifkan environment melalui skrip instalasi SDP dan catat patch yang dipakai.
2. Periksa toolchain dan opsi image dengan perintah di bawah. Siapkan image QEMU dengan instrumented kernel, utilitas SAT, serta library target yang akan diuji.
3. Boot image dengan launcher dari tooling QNX. Program di `tests/smoke/platform.c` memanggil `uname()`. Saat mengujinya di VM, catat nilai OS, release, dan arsitektur yang benar-benar dilaporkan.
4. Rekam satu native trace, simpan fixture beserta metadata, dan cocokkan hasil parser dengan rekaman tersebut. Rincian pemeriksaan ada di [checklist implementasi](docs/TASKS.md).

```sh
qcc -V
mkqnximage --help
```

## Recorder

Gunakan `iris-recorder` pada target QNX untuk mengawasi workload atau mengambil capture manual. Setiap insiden menyimpan trace SAT dan manifest berisi checksum, waktu trigger, dan kualitas capture. [Panduan operasi recorder](docs/runbooks/recorder.md)

## Analisis insiden

Pada guest, jalankan `iris-analyzerd --data-dir /data/iris-state --once` untuk mengimpor insiden dari `/data/iris-state/spool`. Gunakan `--spool DIR` jika recorder memakai direktori lain. Untuk mode layanan, hilangkan `--once` dan periksa status dengan `iris-analyzerd --health`. Hasil rekonstruksi scheduling dan IPC tersimpan di SQLite. [Panduan analisis](docs/runbooks/analysis.md)

## Struktur proyek

| Lokasi | Isi |
|---|---|
| `docs/` | Spesifikasi, arsitektur, checklist, dan progres pengembangan |
| `cmake/` | Toolchain cross-build QNX x86_64 |
| `src/core/`, `src/parser/`, `src/daemon/` | Rekonstruksi, penyimpanan SQLite, adapter libtraceparser, dan layanan IPC analisis |
| `contracts/` | Schema manifest dan event, serta kontrak IPC v1 |
| `src/recorder/` | Recorder dan worker ekspor artifact |
| `config/recorder.json` | Konfigurasi recorder pada target |
| `tests/smoke/` | Smoke test platform, SQLite, ncurses, IPC, dan parser trace |
| `lab/qnx/prebuilt/` | Dua biner QNX awal untuk referensi |
| `build/host/`, `build/qnx/` | Direktori keluaran yang dibuat saat build dari root proyek |

## Panduan repositori

| Berkas | Kapan digunakan |
|---|---|
| [development.md](docs/development.md) | Memeriksa spesifikasi teknis lengkap, contoh kontrak, dan referensi QNX |
| [PRD.md](docs/PRD.md) | Memeriksa cakupan produk, prioritas, dan kriteria penerimaan |
| [ARCHITECTURE.md](docs/ARCHITECTURE.md) | Menelusuri aliran data, batas proses, dan pilihan stack |
| [TASKS.md](docs/TASKS.md) | Memilih pekerjaan berikutnya dan memeriksa kriteria penerimaan tiap komponen |
| [CONTEXT.md](docs/CONTEXT.md) | Melanjutkan pekerjaan dari bukti terakhir |
| [AGENTS.md](AGENTS.md) | Mengerjakan perubahan di workspace ini |
| [SECURITY.md](SECURITY.md) | Melaporkan kerentanan dan memeriksa persyaratan keamanan IRIS |
| [.env.example](.env.example) | Melihat contoh nilai konfigurasi yang diusulkan |
