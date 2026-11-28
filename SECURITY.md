# Kebijakan keamanan IRIS

Incident Reconstruction & Inspection System (IRIS) sedang dikembangkan dan telah menguji recorder serta daemon analisis pada VM QNX. Nomor v0.2.0 merujuk pada spesifikasi pengembangan. Belum ada rilis yang dinyatakan mendapat pembaruan keamanan. [Status pengembangan](docs/CONTEXT.md)

## Melaporkan kerentanan

Hubungi pengelola IRIS secara privat melalui jalur komunikasi proyek yang sudah Anda gunakan. Jika Anda belum memiliki kontak privat, mintalah kanal pelaporan kepada pengelola melalui diskusi proyek. Cukup sebutkan bahwa Anda ingin melaporkan masalah keamanan. Simpan rincian teknis untuk percakapan privat. Proyek belum mencantumkan alamat pelaporan khusus.

Sertakan informasi berikut agar pengelola dapat menilai laporan.

- Komponen yang terdampak, revisi kode atau bagian spesifikasi, serta versi QNX SDP jika relevan.
- Perilaku yang diamati, siapa yang dapat memicunya, dan dampaknya pada data, akses, atau ketersediaan workload.
- Kondisi pengujian dan bukti minimum, misalnya kutipan log yang telah disamarkan atau fixture sintetis dari VM lab.

Trace native, core dump, dan bundle insiden dapat memuat data workload. Untuk laporan awal, gunakan ID event dan cuplikan yang diperlukan. Simpan artifact mentah di lokasi dengan akses terbatas dan sepakati cara transfer privat jika pengelola memerlukannya. Keluarkan token, kredensial SSH, dan kunci lisensi SDP dari semua lampiran.

## Persyaratan keamanan rancangan

Kontrol berikut menjadi kriteria implementasi dan pengujian. Status validasinya mengikuti [checklist implementasi](docs/TASKS.md).

| Area | Persyaratan |
|---|---|
| Layanan QNX | Gunakan IPC lokal dengan pemeriksaan identitas OS dan otorisasi per operasi. Batasi izin tracing pada recorder. Catat operasi capture, replay, dan ekspor untuk audit. |
| Bukti insiden | Nonaktifkan perekaman payload IPC dan pengumpulan core dump secara default. Batasi akses spool, enkripsi penyimpanan data sensitif, dan periksa referensi insiden sebelum menghapus artifact. |
| Impor dan tampilan | Periksa manifest, checksum, ukuran, dan path sebelum mengekstrak anggota bundle. Tolak symlink dan path yang keluar dari direktori tujuan. Jalankan parser dengan hak minimum dan saring karakter kontrol sebelum menampilkan log di terminal. |
| Ketersediaan workload | Batasi antrean, penggunaan disk, dan waktu tunggu IPC. Saat kapasitas habis, catat drop dan gap agar kegagalan perekaman terlihat dan workload tetap berjalan. |
| Scenario replay | Batasi injeksi fault pada VM lab terisolasi dengan skenario yang diizinkan, kuota, dan batas waktu. Manifest hanya boleh memilih operasi yang telah ditentukan. |
| Analisis AI opsional | Kirim hanya bukti terpilih yang sudah disanitasi. Perlakukan isi log sebagai data tak tepercaya dan batasi adapter pada analisis tanpa akses eksekusi perintah atau perubahan konfigurasi target. |

Rincian protokol, model deployment, dan pengujian keamanan tercantum dalam [spesifikasi pengembangan](docs/development.md).
