#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <unistd.h>

int main() {
    using Clock = std::chrono::steady_clock;
    using Nanoseconds = std::chrono::nanoseconds;
    constexpr int warmup = 100;
    constexpr int samples = 10000;
    std::array<long long, samples> latency{};
    int pipe_fds[2];
    if (pipe(pipe_fds) == -1) {
        std::perror("pipe");
        return 1;
    }

    // One byte per iteration keeps the pipe below capacity without a helper thread.
    for (int i = -warmup; i < samples; ++i) {
        char sent = static_cast<char>(i % 100);
        char received = 0;
        auto start = Clock::now();
        if (write(pipe_fds[1], &sent, 1) != 1 || read(pipe_fds[0], &received, 1) != 1) {
            std::fputs("Incomplete pipe transaction\n", stderr);
            return 1;
        }
        auto stop = Clock::now();
        if (received != sent) {
            std::fputs("Pipe payload mismatch\n", stderr);
            return 1;
        }
        if (i >= 0) {
            latency[i] = std::chrono::duration_cast<Nanoseconds>(stop - start).count();
        }
    }
    close(pipe_fds[0]);
    close(pipe_fds[1]);
    std::sort(latency.begin(), latency.end());
    std::printf("{\"workload\":\"pipe-roundtrip\",\"samples\":%d,\"warmup\":%d,"
                "\"p50_ns\":%lld,\"p95_ns\":%lld,\"p99_ns\":%lld,\"max_ns\":%lld}\n",
                samples, warmup, latency[samples / 2 - 1], latency[samples * 95 / 100 - 1],
                latency[samples * 99 / 100 - 1], latency.back());
    return 0;
}
