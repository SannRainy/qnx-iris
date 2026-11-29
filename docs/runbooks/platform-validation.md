# Validasi platform IRIS

Jalankan perintah build dari root repo. Probe berawalan `iris-` di `tests/smoke/` hanya menguji prasyarat platform. Hasil pengujian yang sudah dijalankan tercatat di [CONTEXT.md](../CONTEXT.md).

## Host POSIX

Dengan CMake ≥ 3.20, compiler C/C++17, header serta library OpenSSL Crypto, SQLite3, dan ncurses, jalankan:

```sh
cmake -S . -B build/host -DIRIS_PLATFORM=posix -DIRIS_BUILD_TESTS=ON
cmake --build build/host
ctest --test-dir build/host --output-on-failure
./build/host/iris-terminal-smoke
```

CTest menjalankan probe platform, SQLite, uji core analisis, dan uji lifecycle recorder jika Python 3 tersedia. Jalankan probe ncurses dari terminal agar terminfo dan pemulihan layar ikut diuji. Untuk mengulang pengukuran host ketika CMake belum tersedia, kompilasi langsung ke direktori sementara.

```sh
probe_dir=$(mktemp -d)
cc tests/smoke/platform.c -o "$probe_dir/iris-platform" && "$probe_dir/iris-platform"
c++ -std=c++17 tests/smoke/sqlite.cpp -lsqlite3 -o "$probe_dir/iris-sqlite-smoke" && "$probe_dir/iris-sqlite-smoke"
c++ -std=c++17 tests/smoke/terminal.cpp -lncurses -o "$probe_dir/iris-terminal-smoke" && "$probe_dir/iris-terminal-smoke"
```

## Build di container QNX

Dari root repo pada terminal yang memiliki akses Docker, jalankan perintah berikut dengan image dan volume pengembangan IRIS.

```sh
docker run --rm --pull=never -v "$PWD":/workspace -v qnx-home:/root -w /workspace qnx-host bash lab/qnx/build-probes.sh
```

Gunakan Docker context yang menyimpan image lokal `qnx-host`. Jika Docker melaporkan image tidak ditemukan, periksa `docker context show` dan `docker image ls qnx-host` dari terminal yang sebelumnya berhasil. Flag `--pull=never` mempertahankan penggunaan image lokal.

Skrip memakai environment SDP aktif atau mencari `qnxsdp-env.sh` di `/root`, `/opt`, dan `/usr/local`. Jika ada beberapa instalasi, tambahkan path skrip yang dipilih sebagai argumen. Log setiap percobaan tersimpan di `build/qnx-validation/`. Sesudah build berhasil, log memuat SHA-256 untuk recorder, daemon analisis, parser, lima probe, dan satu workload. Bila utilitas `file` tersedia di container, skrip juga memverifikasi format ELF serta interpreter. Jika utilitas itu hanya tersedia di host, jalankan `file` pada semua executable dari direktori output. Salin executable dari direktori yang dilaporkan ke VM. Versi patch SDP tetap perlu dicatat dari inventaris paket.

Jika CMake tersedia, hasil build ada di `build/qnx/`. Jika CMake belum terpasang, skrip memakai driver QNX untuk membangun di `build/qnx-direct/`. Jalur langsung ini menguji compiler, header, dan library target. Pengujian integrasi CMake dicatat tersendiri.

Untuk menguji kedua jalur CMake dan mencatat paket SDP, jalankan `bash lab/qnx/validate-build.sh` dalam container Linux dengan CMake ≥ 3.20, CTest, compiler host, header SQLite dan ncurses, serta SDP x86_64. Skrip menjalankan CTest pada build native sebelum mengaktifkan SDP dan melakukan cross-build.

Untuk mencari image yang sudah tersedia, jalankan `bash lab/qnx/inspect-vm.sh` dari root repo di dalam container. Hasilnya dapat diperiksa dari host di `build/qnx-validation/`.

## Cross-build manual dan boot

1. Pada host Linux dengan SDP 8.0 berlisensi, aktifkan environment instalasi. Catat patch dari inventaris paket, varian compiler dari `qcc -V`, dan identitas image. Sysroot harus berisi paket x86_64, header dan library target untuk ncurses, SQLite3, serta libtraceparser.
2. Konfigurasi dan bangun probe dengan perintah berikut. Periksa hasil `file` untuk memastikan binary ELF x86-64 dengan loader QNX.
3. Siapkan image QEMU x86_64 dengan instrumented kernel, tracelogger, terminfo, dan runtime library yang diperlukan. Boot dengan launcher yang dihasilkan tooling image. Catat build image, vCPU, RAM, dan versi emulator.
4. Salin recorder, lima probe, dan workload baseline ke direktori kerja pada VM. Jalankan probe platform, SQLite, ncurses (melalui console/PTY), dan IPC. Simpan output dan exit code. Periksa OS QNX dan arsitektur x86_64 dari hasil uname.

```sh
cmake -S . -B build/qnx -DCMAKE_TOOLCHAIN_FILE=cmake/qnx-x86_64.cmake
cmake --build build/qnx
file build/qnx/iris-*
```

## Menjalankan guest pada macOS arm64

Untuk pemakaian dashboard sehari-hari, gunakan [launcher IRIS](qnx-launcher.md). Langkah manual di bawah tetap tersedia untuk pengujian platform.

Buat direktori image di luar repo. Dari host dengan Docker, jalankan build image menggunakan SDP dan executable yang sudah di-cross-build. Skrip memilih `build/qnx/` jika berisi build CMake atau memakai `build/qnx-direct/`; path build dapat diberikan sebagai argumen kedua. Konfigurasi ini memasukkan probe ke `/data/iris` serta dependensi ELF ke `/data/iris/lib`.

```sh
image_root=$(mktemp -d /private/tmp/iris-qnx-vm.XXXXXX)
docker run --rm --pull=never -v "$PWD":/workspace -v qnx-home:/root \
  -v "$image_root":/images -w /workspace qnx-host bash lab/qnx/build-vm.sh /images
```

Pada direktori baru ini, `guest-*/output` berisi IFS multiboot serta disk IDE mentah. Boot dengan salinan disk agar hasil build dapat digunakan kembali untuk percobaan berikutnya.

```sh
out=$(echo "$image_root"/guest-*/output)
run_dir=$(mktemp -d /private/tmp/iris-qnx-run.XXXXXX)
cp "$out/disk-qemu" "$run_dir/disk.raw"
script -q "$run_dir/serial.log" qemu-system-x86_64 -accel tcg -machine pc -cpu max \
  -m 1024 -smp 2 -kernel "$out/ifs.bin" -drive "file=$run_dir/disk.raw,format=raw,if=ide" \
  -nic none -display none -monitor none -serial mon:stdio -no-reboot
```

Sesudah filesystem termount, jalankan dari **console guest**. Setiap probe mengembalikan status 0 jika berhasil. Gunakan `sync` dan `shutdown` untuk mengakhiri pengujian.

```sh
cd /data/iris
export PATH=/data/iris:$PATH LD_LIBRARY_PATH=/data/iris/lib:$LD_LIBRARY_PATH
uname -a
iris-platform && iris-sqlite-smoke && iris-ipc-smoke && iris-terminal-smoke
```

## Fixture native dan baseline

Pada VM lab, gunakan satu collector SAT. Dari direktori kerja baru yang writable, rekam sesi pendek dengan batas waktu dan ukuran. Simpan pesan diagnostik bersama trace. Jalankan parser setelah collector selesai. [Referensi tracelogger](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/t/tracelogger.html)

```sh
tracelogger -s 2 -S 8M -v -f platform-smoke.kev >capture.log 2>&1 &&
    ./iris-trace-smoke platform-smoke.kev
```

Parser harus selesai dengan kode 0 dan melaporkan sedikitnya satu event CONTROLBUFFER. Simpan file .kev di penyimpanan lab dan hitung SHA-256 pada host build (misalnya `sha256sum platform-smoke.kev` di Linux). Catat hash, ukuran, versi parser, mode capture, build image, dan jumlah callback. Cocokkan event dengan inspeksi independen menggunakan traceprinter. [Referensi libtraceparser](https://qnx.com/developers/docs/8.0/com.qnx.doc.sat/topic/datainterpretation_traceparser_library.html)

Workload `iris-pipe-baseline` mengukur durasi satu pasang syscall tulis/baca pada pipe POSIX menggunakan clock monotonik. Setiap eksekusi menghasilkan satu baris JSON berisi 10.000 sampel sesudah 100 iterasi pemanasan serta p50, p95, p99, dan maksimum dalam nanodetik. Jalankan biner yang sama pada VM lab, lima kali per kondisi.

```sh
# Pada target, di direktori hasil baru untuk setiap pasangan percobaan.
./iris-pipe-baseline > baseline.json
# Jalankan saat collector SAT aktif dan catat window capture.
./iris-pipe-baseline > traced.json
```

Hitung kenaikan p99 untuk setiap pasangan dengan `100 × (traced.p99_ns / baseline.p99_ns − 1)`. Pastikan window mencakup seluruh workload, lalu catat durasi, latensi, jumlah event terdekode per detik, ukuran trace, dan indikasi drop. Jumlah callback CONTROLBUFFER menghitung penanda buffer saja. Tandai metrik yang belum terukur dan simpan output mentah untuk perbandingan. Hasil VM menguji kelayakan fungsional. Anggaran real-time produk memerlukan pengukuran hardware.
