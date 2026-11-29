# Verifikasi grid dan performa TUI

Golden test berjalan sebagai bagian dari `client-integration`. Test membandingkan teks dan posisi pada grid 120x30 dari PTY VT100 terhadap [`timeline-120x30.txt`](../../tests/client/timeline-120x30.txt), bukan byte escape ANSI. Spasi di dalam baris dipertahankan; spasi kosong di ujung baris diabaikan.

## Hasil VM referensi

Diuji 29 November 2026 di macOS arm64 Apple M2, QEMU 11.1.3/TCG, guest QNX 8.0.0 x86_64, 2 vCPU, RAM 1024 MiB, jaringan nonaktif dan `TERM=qansi` pada 120x30. Fixture SQLite berisi 1.000.000 event dan 200.000 baris evidence. TUI membaca halaman pertama timeline melalui daemon native.

| Metrik | Sebelum penyesuaian redraw | Setelah penyesuaian | Budget |
|---|---:|---:|---:|
| Render p95 | 24,64 ms | 19,24 ms | < 50 ms |
| Input p95 | 109,90 ms | 45,41 ms | < 100 ms |
| CPU TUI saat idle | 0,25% | 0,24% | < 2% |

Render mengukur `draw()` sampai `doupdate()` selesai di guest. Input mengukur dari host mengirim `[` atau `]` sampai baris pilihan berubah di grid konsol; sampel ini tidak memicu query halaman baru. Keduanya memakai 5 pemanasan dan 60 sampel dengan p95 nearest-rank. Idle memakai delta CPU user dan system proses TUI dari `getrusage` selama sekitar 15 detik, dinormalisasi terhadap satu vCPU. Ini bukan benchmark IPC lintas halaman, agregasi seluruh capture, overhead daemon, atau jaminan kinerja perangkat nyata.

Log lokal: `build/qnx-validation/build-OE81M1`, `build/qnx-validation/tui-benchmark-tuned-serial.log`, dan `build/qnx-validation/tui-benchmark-tuned.json` (sampel mentah). CTest host lulus 5/5.

## Ulangi pengujian

Dari root repo setelah cross-build QNX. Contoh ini memakai `build/qnx-direct`; ganti dengan `build/qnx` jika memakai hasil CMake.

```sh
ctest --test-dir build/phase-ui-host -R client-integration --output-on-failure
python3 tests/client/benchmark_tui.py --seed build/qnx-validation/tui-reference.sqlite

image_root=$(mktemp -d /private/tmp/iris-tui-bench.XXXXXX)
docker run --rm --pull=never -v "$PWD":/workspace -v qnx-home:/root \
  -v "$image_root":/images -w /workspace \
  -e IRIS_BENCHMARK_DB=/workspace/build/qnx-validation/tui-reference.sqlite \
  qnx-host bash lab/qnx/build-vm.sh /images /workspace/build/qnx-direct

out=$(echo "$image_root"/guest-*/output)
python3 tests/client/benchmark_tui.py --image "$out" \
  --log build/qnx-validation/tui-reference-serial.log
```

`--seed` memerlukan tujuan yang belum ada. Pakai kembali fixture yang sudah dibuat untuk pengulangan berikutnya. Harness menjalankan VM lab terpisah dengan snapshot disk, mengaktifkan `IRIS_TUI_PROFILE` hanya selama pengujian, memeriksa pemulihan terminal, dan mencetak hasil JSON ke stdout.
