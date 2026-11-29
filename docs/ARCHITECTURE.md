# Arsitektur dan stack IRIS

Status rancangan v0.2.0. Target utama adalah QNX SDP 8.0 x86_64. Pemisahan proses memungkinkan recorder terus bekerja ketika dashboard ditutup atau daemon analisis berhenti.

## Jalur data dan tanggung jawab

| Komponen | Stack | Input dan output |
|---|---|---|
| Workload dan supervisor | Marker aplikasi, QNX, `waitpid()` | Marker memberi identitas job atau korelasi IPC. Status terminasi child menyediakan bukti bagi crash trigger. |
| `iris-recorder` | C++17, QCC, SAT, `TraceEvent()`, `tracelogger` | Mengontrol sesi dengan satu collector native dan mengekspor trace ke spool dengan kuota. |
| `iris-trace-parser` | C++17, libtraceparser | Mendekode artifact native pada platform yang kompatibel dan menghasilkan event beserta provenance. |
| `iris-analyzerd` dan `iris_core` | C++17, SQLite C API | Memvalidasi dan mengimpor artifact tersegel, merekonstruksi timeline, menjalankan rules, dan menghasilkan laporan. |
| `iris` dan `irisctl` | C++17, ncurses untuk TUI, IPC native QNX | Mengakses health, insiden, viewport, dan job melalui antarmuka layanan bersama. Mode offline memakai core yang sama. |
| Lab host opsional | Linux, Python 3, QEMU | Menjalankan skenario terisolasi atau adapter AI dan mengembalikan result bundle untuk divalidasi. |
| Build dan test | CMake, QCC/q++, CTest, pytest untuk host | Cross-build dengan sysroot SDP dan uji core portable pada host. Validasi khusus QNX dilakukan pada target. |

## Capture dan penyimpanan

Recorder melewati Idle → Armed → Triggered → Finalizing → Exporting. Setelah ekspor diakui, recorder kembali ke Armed. Kegagalan penyimpanan atau ekspor membawa recorder ke Degraded dengan retry terbatas. Trigger yang berimpitan digabung sesuai policy. Durasi riwayat ring bergantung pada kapasitas dan laju event. Catat retensi aktual, jumlah drop, dan gap saat rearm. Saat mode ring aktif, dashboard menampilkan health dan artifact terakhir. Preview inkremental memerlukan validasi tersendiri.

Exporter memvalidasi checksum sebelum menerbitkan file melalui atomic rename. Trace mentah tetap immutable di filesystem. SQLite menyimpan referensi artifact beserta sessions, events, incidents, findings, dan replay_runs. Gunakan single writer, transaksi batch, WAL, indeks waktu, dan foreign key per koneksi. Impor berulang dikenali melalui session dan SHA-256. Saat startup, rekonsiliasi artifact yatim dan ingestion parsial. Periksa referensi insiden sebelum retention menghapus artifact.

## Rekonstruksi dan kualitas bukti

- Kalibrasi tick native ke nanodetik berdasarkan metadata trace. Simpan nanodetik sebagai integer di SQLite dan string desimal pada JSON. Urutan lintas CPU memerlukan bukti kausal.
- Pertahankan identitas instance untuk menangani PID/TID yang dipakai ulang. Setiap event menunjuk artifact dan record index. Event turunan juga mencatat ID sumber dan versi algoritme.
- Bentuk interval scheduling dari transisi yang diketahui. Tandai batas yang hilang sebagai UNKNOWN. Cocokkan IPC dengan identifier native atau marker eksplisit. Pulse diproses tanpa mengharapkan reply.
- Hitung deadline absolut dari release ditambah relative deadline pada clock monotonik yang sama. Lateness adalah selisih positif completion terhadap deadline. Bukti yang terputus menghasilkan status indeterminate.
- Rules menghasilkan findings dengan evidence ID dan keterbatasan. Render laporan dari revisi analisis tertentu. Event terlambat memicu perhitungan ulang window dan revisi baru.

## Antarmuka dan deployment

Service lokal yang diusulkan adalah `iris.recorder` dan `iris.analysis`, ditemukan lewat `name_attach()` dan `name_open()`. Request/reply memakai keluarga `MsgSend/MsgReceive/MsgReply`. Header v1 memiliki version, opcode, request_id, dan payload_length dengan lebar dan byte order eksplisit. Batas awal payload JSON adalah 64 KiB per pesan. Terapkan otorisasi per operasi, timeout, dan pagination dengan cursor serta snapshot watermark. Job panjang mengembalikan ID untuk dipantau.

Satu thread memiliki terminal. Worker menangani IPC dan mengirim snapshot untuk render. Redraw dibatasi 10 Hz untuk pembaruan latar dan hingga 20 Hz setelah input keyboard. Query timeline hanya mengambil viewport teragregasi dan halaman detail. Offline mode membuka bundle tervalidasi melalui database read-only atau workspace terpisah.

Jalankan recorder lebih dahulu dengan akses tracing yang diperlukan. Analisis dapat dipindah ke VM yang kompatibel bila mengganggu workload. Python hanya diperlukan untuk tooling host opsional. Replay lab memakai allowlist, baseline, timeout, dan disposable VM. Kontrak event, migration SQL, daftar opcode, dan rancangan layout lengkap tersedia dalam [development.md](development.md).
