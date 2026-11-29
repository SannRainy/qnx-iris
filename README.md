# Incident Reconstruction & Inspection System | IRIS

IRIS dirancang untuk membantu engineer QNX menjawab apa yang terjadi sesaat sebelum sebuah proses gagal. Recorder menyimpan trace kernel di sekitar insiden. Dari terminal, engineer dapat memilih insiden, mengikuti perubahan state thread dan pertukaran IPC, lalu memeriksa rekaman asli yang mendukung setiap temuan.

**Status proyek.** Pada guest QNX 8.0.0 x86_64, IRIS telah merekam capture SAT, mengimpor insiden ke SQLite, dan menampilkan hasil lewat IPC lokal serta mode offline. `iris` menyediakan dashboard terminal; `irisctl` menyediakan JSON untuk otomasi. Parser juga mengekspor event beserta provenance ke NDJSON. Validasi performa TUI dan gerbang MVP masih terbuka. [Progres pengembangan](docs/CONTEXT.md)

## Menyiapkan lingkungan QNX

Untuk mencoba dashboard di VM lab dari root repo, siapkan image sekali dengan `./lab/qnx/run-iris.sh --prepare`, lalu jalankan `./lab/qnx/run-iris.sh`. Capture tersimpan antar-sesi pada disk kerja lab. Lihat [panduan launcher](docs/runbooks/qnx-launcher.md).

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

```sh
iris                                 # Dashboard lewat IPC lokal QNX
irisctl status --json
irisctl incidents list --json
iris --db /data/iris-state/iris.sqlite3  # Baca database tanpa daemon
```

[Panduan TUI dan CLI](docs/runbooks/clients.md) menjelaskan navigasi, pagination, dan impor capture offline.

## Struktur proyek

| Lokasi | Isi |
|---|---|
| `docs/` | Spesifikasi, arsitektur, checklist, dan progres pengembangan |
| `cmake/` | Toolchain cross-build QNX x86_64 |
| `src/core/`, `src/parser/`, `src/daemon/` | Rekonstruksi, penyimpanan SQLite, adapter libtraceparser, dan layanan IPC analisis |
| `src/client/`, `tests/client/` | TUI, CLI, query bersama, uji integrasi, dan benchmark |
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
