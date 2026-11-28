# Protokol lokal iris.analysis v1

Service lokal QNX menyediakan operasi baca `GET_HEALTH` (opcode 1). Hanya klien dengan effective UID yang sama dengan daemon dapat membaca snapshot. Server memperoleh UID dari kernel melalui `ConnectClientInfo`. Worker spool memperbarui snapshot setelah scan agar handler IPC dapat menjawab selama impor berlangsung.

| Offset byte | Panjang | Isi |
|---|---|---|
| 0 | 2 | ASCII `IR` |
| 2 | 2 | Versi, nilai 1 |
| 4 | 2 | Opcode |
| 6 | 2 | Flags, nilai 0 |
| 8 | 4 | Request ID milik klien |
| 12 | 4 | Jumlah byte payload, maksimum 65.536 |
| 16 | sesuai panjang | Objek JSON UTF-8 |

Semua integer memakai big-endian. Request health berisi objek kosong `{}`. Reply mengulang opcode dan request ID. Status sukses dari `MsgReply` adalah panjang frame reply aktual. Snapshot awal memuat `state=starting`. Setelah scan sukses, contoh JSON adalah `{"schema_version":1,"incidents":1,"state":"ready"}`. State `degraded` menunjukkan kegagalan saat scan atau impor.

Error dikirim melalui `MsgError`. Versi atau opcode yang belum didukung menghasilkan `ENOTSUP`, akses ditolak menghasilkan `EACCES`, header atau JSON rusak menghasilkan `EINVAL`, dan panjang yang salah menghasilkan `EMSGSIZE`. Klien memasang timeout kernel satu detik untuk send/reply. Viewport, pagination, dan job memiliki opcode cadangan dalam spesifikasi pengembangan.
