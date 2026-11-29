# Menginspeksi insiden dengan TUI dan CLI

Pada guest QNX, jalankan daemon dengan UID yang sama dengan klien. Jika memakai image lab, tambahkan `/data/iris` ke `PATH` dan `/data/iris/lib` ke `LD_LIBRARY_PATH`. Gunakan `TERM` yang sesuai dengan terminal dan tersedia di terminfo guest. Console serial image lab telah diuji dengan `TERM=qansi`.

```sh
iris-analyzerd --data-dir /data/iris-state &
irisctl status --json
irisctl incidents list --json
iris
```

Di Overview, tekan `Enter` atau `2` untuk membuka daftar insiden. Pilih dengan panah atas/bawah, lalu tekan `Enter` untuk langsung membuka timeline CPU/thread atau `i` untuk membaca detail insiden. `3` membuka timeline, `4` membuka IPC, `Enter` pada baris event membuka bukti sumber, dan `Esc` kembali. Petunjuk tombol di bagian bawah mengikuti layar aktif.

Untuk capture dengan banyak halaman, timeline mulai dari rentang event pada halaman aktif (`Page window`). `PgUp` / `PgDn` berpindah halaman; `[` / `]` menelusuri event dan juga berpindah halaman saat mencapai batas. Tekan `w` untuk membandingkan dengan rentang seluruh capture. Tampilan penuh tidak memuat event tambahan. Area yang belum dimuat, gap, dan cakupan yang belum pasti tetap ditandai `?`, bukan idle. Tidak ada live preview dari ring SAT.

Gunakan `+` / `-` untuk zoom, `g` untuk kembali ke halaman pertama dan skala awal, `/` untuk filter seperti `pid=42 cpu=0`, dan `f` untuk mencari dalam halaman aktif. `Space` memulai atau menjeda playback historis per event, `<` / `>` mengatur kecepatan, `?` membuka bantuan, dan `q` keluar.

Label `Single timestamp (ns)` berarti jendela hanya memuat satu titik waktu. Tanda state pada titik itu adalah observasi, bukan interval yang dapat dipakai untuk menghitung durasi.

Gunakan terminal setidaknya 120 kolom x 30 baris agar timeline menampilkan `Event Stream` dan `Event Inspector` berdampingan. Inspector mengikuti baris terpilih; tekan `Enter` untuk membuka bukti lengkap. Penggaris menampilkan offset dari awal jendela aktif, bukan waktu relatif terhadap crash. Jam SAT absolut tetap tersedia di detail event.

Ukuran minimum terminal 64 kolom x 20 baris. Terminal sempit memakai daftar satu kolom; buka bukti event untuk melihat detail yang tersembunyi. Blok timeline memakai warna jika terminfo mendukungnya; gunakan `NO_COLOR=1 iris` untuk memaksa simbol monokrom.

## Pagination dan otomasi

```sh
irisctl incidents show incident-Ab12Cd --json
irisctl events incident-Ab12Cd --limit 16 --json
irisctl ipc incident-Ab12Cd --limit 16 --json
irisctl timeline incident-Ab12Cd --cpu 0 --from 1000000 --to 2000000 --json
```

Ganti ID dan rentang waktu dengan nilai dari daftar serta detail insiden. Untuk halaman selanjutnya, teruskan `next.after_ts` dan `next.after_seq` sebagai `--after-ts` dan `--after-seq` tanpa mengubah filter. Daftar insiden memakai `--after-id`. `next: null` berarti tidak ada halaman berikutnya. Gunakan parser JSON yang menyimpan integer 64-bit secara tepat. Output sukses berupa JSON pada stdout; diagnosis ada di stderr. Exit code: `0` berhasil, `2` argumen tidak valid, `3` layanan tidak tersedia/sibuk/timeout, `4` akses ditolak, `5` operasi gagal.

## Tanpa daemon

```sh
iris --db /data/iris-state/iris.sqlite3
irisctl --db /data/iris-state/iris.sqlite3 incidents list --json
iris --offline /data/iris-state/spool/incident-Ab12Cd
irisctl --db /data/offline.sqlite3 bundle import /data/iris-state/spool/incident-Ab12Cd
```

`--db` membuka database analisis yang sudah ada secara read-only pada QNX atau host, kecuali pada perintah `bundle import`. Gunakan direktori capture tersegel `incident-*` dengan `manifest.json` dan `trace.kev` sebagai bundle v1. `--offline` mengimpor capture ke workspace sementara privat; `bundle import` menyimpan hasil ke database eksplisit dan mengembalikan `imported: false` untuk impor identik. Keduanya memerlukan parser native QNX. Baca database yang sudah diimpor untuk analisis di host. Jangan salin database hidup tanpa menyertakan konsistensi WAL; gunakan database hasil backup konsisten atau hentikan writer terlebih dahulu. Bundle archive/export, trigger via CLI, dan report belum diimplementasikan.
