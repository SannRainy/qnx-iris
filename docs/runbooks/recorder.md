# Mengoperasikan recorder pada QNX

`iris-recorder` mengelola satu proses SAT `tracelogger` dan satu workload child opsional. Di image lab IRIS, jalankan perintah berikut dari console guest setelah filesystem termount.

```sh
cd /data/iris
export LD_LIBRARY_PATH=/data/iris/lib:$LD_LIBRARY_PATH
./iris-recorder --config /data/iris/recorder.json \
  --spool /data/iris-spool --tracelogger /data/iris/tracelogger &
recorder=$!
```

Tunggu keluaran `state=Armed`, kemudian gunakan `kill -USR1 "$recorder"` untuk meminta capture. Recorder menunggu window pasca-trigger, menghentikan collector dengan SIGINT, lalu worker ekspor memeriksa batas buffer native dan menghitung SHA-256. Saat keluaran menunjukkan `sealed=true`, direktori `incident-*/` di spool berisi `trace.kev` dan `manifest.json`. Periksa SHA-256 dengan `openssl dgst -sha256` dan buka trace dengan `iris-trace-smoke` atau `traceprinter`. Tunggu `state=Armed` berikutnya untuk capture selanjutnya. Akhiri dengan `kill -TERM "$recorder"; wait "$recorder"`.

## Trigger dan waktu

- Untuk memantau workload proyek, tambahkan `-- /path/ke/workload argumen` pada perintah start. Recorder memulai workload satu kali. Kematian oleh sinyal menghasilkan trigger `abnormal_exit` dengan PID, status mentah dari waitpid, dan nomor sinyal. Exit biasa, termasuk exit code nonnol, dicatat di log.
- Trigger yang diterima selama window yang sama memakai satu manifest. Sinyal UNIX standar dapat digabung oleh kernel. `manual_signals` menghitung sinyal yang sampai ke proses. Saat recorder berhenti di tengah window, `stop_requested_ns` menunjukkan waktu aktual permintaan stop.
- Timestamp memakai clock monotonik target. Selisih `armed_ns` dan `previous_stop_requested_ns` menunjukkan rentang dari permintaan stop sesi sebelumnya sampai recorder mengamati header sesi baru. Retensi ring aktual bergantung laju event. Nilai `actual_pretrigger_ns: null` berarti durasi belum dihitung dari event.
- Profil fast merekam lifecycle proses, state thread, marker aplikasi, dan metadata komunikasi. Filter menonaktifkan kelas kernel call, interrupt, dan system. `drop_markers` menghitung marker DROPPED yang masih ada dalam trace. Data sebelum overwrite ring dapat hilang tanpa marker tersebut. [Event SAT QNX](https://qnx.com/developers/docs/8.0/com.qnx.doc.sat/topic/kercall_table_Events.html)

## Konfigurasi dan penyimpanan

File [recorder.json](../../config/recorder.json) memakai ring capture, target retensi 30 detik, window pasca-trigger 5 detik, kuota 256 MiB, dan trigger manual serta abnormal exit. Pada QNX, `--config` membaca JSON menggunakan libjson. Environment yang dibaca adalah `IRIS_DATA_DIR` (spool default di subdirektori `spool/`), `IRIS_POST_TRIGGER_SECONDS`, dan `IRIS_SPOOL_LIMIT_MIB`. Opsi CLI diterapkan sesuai urutan setelah environment. Untuk menimpa nilai JSON, taruh `--post-seconds` atau `--quota-mib` setelah `--config`.

Gunakan direktori spool khusus milik identitas layanan. Dua instance IRIS saling mengecualikan melalui lock kernel di `/tmp/iris-recorder.lock`. Koordinasikan kepemilikan SAT dengan operator IDE dan collector eksternal. [Aturan satu collector SAT](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/t/tracelogger.html)

Setiap sesi menulis di direktori privat `.stage-*`. Batas file trace dihitung dari kuota tersisa dan ruang bebas, dengan maksimum 4 MiB per capture. Direktori insiden dipublikasikan melalui rename setelah collector keluar dan manifest ditutup. Konsumen hanya membaca direktori `incident-*`. Kegagalan ekspor dicoba sampai tiga kali memakai identitas yang sama. Kegagalan permanen mempertahankan staging untuk inspeksi. Saat kapasitas habis, recorder melaporkan `Degraded`, menghitung trigger yang terlewat, dan memeriksa kembali kapasitas setiap dua detik. Workload yang diawasi dapat tetap berjalan. Pindahkan insiden yang sudah diarsipkan untuk mengosongkan kuota.

Manifest dan trace dipublikasikan secara atomik pada filesystem lokal. Setelah listrik padam atau recorder dibunuh paksa, periksa staging dan kepemilikan collector sebelum restart. Durabilitas terhadap power loss serta overhead pada hardware produksi masih memerlukan validasi.
