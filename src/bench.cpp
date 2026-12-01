#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

#include "kv/store.h"

namespace {

using Clock = std::chrono::steady_clock;

double ToSeconds(Clock::duration d) {
    return std::chrono::duration<double>(d).count();
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3 && argc != 4) {
        std::cerr << "usage: kv_bench <wal> <count> [nosync]\n";
        return 2;
    }

    const std::size_t n = static_cast<std::size_t>(std::stoul(argv[2]));
    std::remove(argv[1]);

    kv::Config config;
    if (argc == 4 && std::string(argv[3]) == "nosync") {
        config.sync = kv::SyncMode::NoSync;
    }
    kv::KVStore store(argv[1], config);
    if (store.Open() != kv::Status::Ok) {
        std::cerr << "open failed\n";
        return 1;
    }

    const auto put_start = Clock::now();
    for (std::size_t i = 0; i < n; ++i) {
        const std::string key = "k" + std::to_string(i);
        const std::string value = "v" + std::to_string(i);
        if (store.Put(key, value) != kv::Status::Ok) {
            std::cerr << "put failed at " << i << "\n";
            return 1;
        }
    }
    const auto put_end = Clock::now();

    std::vector<double> latencies;
    latencies.reserve(n);
    const auto get_start = Clock::now();
    for (std::size_t i = 0; i < n; ++i) {
        const std::string key = "k" + std::to_string(i);
        std::string out;
        const auto g0 = Clock::now();
        if (store.Get(key, &out) != kv::Status::Ok) {
            std::cerr << "get failed at " << i << "\n";
            return 1;
        }
        const auto g1 = Clock::now();
        latencies.push_back(ToSeconds(g1 - g0));
    }
    const auto get_end = Clock::now();

    std::sort(latencies.begin(), latencies.end());
    const std::size_t p99_index =
        std::min(static_cast<std::size_t>(static_cast<double>(latencies.size()) * 0.99),
                 latencies.size() - 1);
    const double p99 = latencies[p99_index];

    const double put_secs = ToSeconds(put_end - put_start);
    const double get_secs = ToSeconds(get_end - get_start);

    std::printf("count         = %zu\n", n);
    std::printf("put ops/sec   = %.1f\n", static_cast<double>(n) / put_secs);
    std::printf("get ops/sec   = %.1f\n", static_cast<double>(n) / get_secs);
    std::printf("get p99 (us)  = %.1f\n", p99 * 1e6);

    return 0;
}
