# Kebutuhan produk IRIS

**Tujuan.** Engineer embedded perlu mengetahui urutan aktivitas scheduler, IPC, dan proses di sekitar insiden QNX. IRIS harus mempertahankan bukti asli, menunjukkan bagian rekaman yang hilang, dan memungkinkan engineer memeriksa alasan di balik hipotesis akar masalah. Workload real-time harus tetap berfungsi saat recorder atau komponen analisis tidak tersedia.

## Kebutuhan dan kriteria penerimaan

| ID | Prioritas | Kemampuan | Bukti penerimaan |
|---|---|---|---|
| FR-01 | P0 | Rekam kernel event | Trace native dapat dibuka kembali dengan timestamp, CPU, dan referensi rekaman sumber. |
| FR-02 | P0 | Telusuri IPC | Send, receive, dan reply dikorelasikan jika identifier mendukung. Event ambigu atau tanpa pasangan terlihat. |
| FR-03 | P0 | Deteksi crash proses | Terminasi abnormal workload menghasilkan insiden dengan bukti status terminasi dan konteks trace. |
| FR-04 | P0 | Periksa scheduling | Pengguna dapat memeriksa interval RUNNING, READY, BLOCKED, dan UNKNOWN, termasuk gap. |
| FR-05 | P1 | Deteksi deadline miss | Untuk job dengan kontrak eksplisit, sistem menghitung lateness dan membedakan bukti tidak lengkap. |
| FR-06 | P0 | Jelajahi timeline | Pengguna dapat melakukan zoom, filter PID/TID/CPU, seek, playback, dan membuka detail event terpilih. |
| FR-07 | P1 | Ulangi skenario terkontrol | Skenario yang diizinkan berjalan pada VM terisolasi dan hasilnya dapat dibandingkan dengan baseline. |
| FR-08 | P2 | Bantu RCA dengan AI | Setiap hipotesis menyertakan ID bukti yang valid, confidence kualitatif, dan keterbatasan. |
| FR-09 | P1 | Ekspor laporan | Markdown dan JSON dapat diregenerasi dari evidence dan revisi analisis yang sama. |

P0 menentukan MVP. P1 memperluas alur deteksi, reproduksi, dan pelaporan. P2 menyediakan adapter AI opsional di host. Replay instruksi CPU bit-exact, pemulihan sembarang state, sertifikasi keselamatan, dan kendali perangkat produksi berada di luar cakupan.

## Penerimaan MVP

Pada QNX yang boot dengan instrumented kernel, crash workload uji harus menghasilkan artifact yang dapat diverifikasi. Impor ulang bundle harus idempotent. Dari timeline, engineer harus dapat menemukan dan memutar ulang event, memeriksa IPC dan scheduling, menelusuri provenance, serta mengenali gap. Tim harus dapat mengulangi alur end-to-end dan memeriksa catatan overhead, keterbatasan, serta setiap kehilangan data. Repository harus bebas dari deployment secret.

## Target kualitas awal

| Area | Target untuk divalidasi |
|---|---|
| Ingestion dan query | 10.000 event ternormalisasi/detik pada analysis VM. Query viewport pada 1 juta event memiliki p95 < 500 ms. |
| Notifikasi | p95 < 2 detik sejak event tersedia bagi daemon analisis. |
| Recorder | Tambahan CPU ≤ 5 poin persentase dan kenaikan latensi workload p99 ≤ 5% pada benchmark hardware yang disepakati. Nol kehilangan data tanpa indikator. |
| Terminal | Pada VM referensi, render p95 < 50 ms pada 120×30, respons input p95 < 100 ms, dan CPU idle TUI < 2%. Layout ringkas bekerja pada 80×24. |

Angka ini menunggu pengukuran. Kontrak deadline tiap workload tetap menjadi dasar penerimaan real-time. [Spesifikasi pengujian dan roadmap](development.md)
