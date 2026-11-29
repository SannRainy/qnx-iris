#include "../core/analysis.hpp"
#include "../client/client.hpp"
#include "service.hpp"
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <set>
#include <thread>
#include <sys/stat.h>

namespace fs = std::filesystem;
using namespace iris::analysis;
namespace {
volatile std::sig_atomic_t stopping = 0;
void stop(int) { stopping = 1; }

bool scan(Store &store, const fs::path &spool, std::set<fs::path> &done) {
    bool ok = true;
    std::set<fs::path> present;
    for (auto &entry : fs::directory_iterator(spool)) {
        const auto &p = entry.path();
        if (p.filename().string().rfind("incident-", 0) != 0) continue;
        if (done.count(p)) {
            present.insert(p);
            continue;
        }
        try {
            if (store.import(p, decode_native)) std::cout << "imported " << p.filename() << std::endl;
            present.insert(p);
        } catch (const std::exception &e) {
            std::cerr << "incident rejected: " << e.what() << '\n';
            ok = false;
        }
    }
    done.swap(present);
    return ok;
}
} // namespace

int main(int argc, char **argv) try {
    if (argc == 2 && std::string(argv[1]) == "--health") {
        std::cout << iris::ipc::fetch_health() << '\n';
        return 0;
    }
    fs::path data = std::getenv("IRIS_DATA_DIR") ? std::getenv("IRIS_DATA_DIR") : "/var/iris";
    fs::path db = std::getenv("IRIS_DB_PATH") ? std::getenv("IRIS_DB_PATH") : "";
    fs::path spool;
    bool once = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--once")
            once = true;
        else if (arg == "--data-dir" && i + 1 < argc)
            data = argv[++i];
        else if (arg == "--spool" && i + 1 < argc)
            spool = argv[++i];
        else if (arg == "--db" && i + 1 < argc)
            db = argv[++i];
        else
            throw std::runtime_error(
                "usage: iris-analyzerd [--data-dir DIR] [--spool DIR] [--db FILE] [--once] | --health");
    }
    umask(0077);
    if (spool.empty()) spool = data / "spool";
    if (db.empty()) db = data / "iris.sqlite3";
    if (db.has_parent_path()) fs::create_directories(db.parent_path());
    fs::create_directories(spool);
    Store store(db);
    std::set<fs::path> done;
    if (once) {
        bool ok = scan(store, spool, done);
        std::cout << store.health() << '\n';
        return ok ? 0 : 1;
    }
    std::signal(SIGINT, stop);
    std::signal(SIGTERM, stop);
    std::mutex lock;
    iris::client::Queries queries(db);
    std::string health = "{\"state\":\"starting\"}";
    std::atomic<bool> active{true};
    std::thread writer([&] {
        while (active && !stopping) {
            std::string status;
            try {
                auto ok = scan(store, spool, done);
                status = store.health();
                status.pop_back();
                status += ok ? ",\"state\":\"ready\"}" : ",\"state\":\"degraded\"}";
            } catch (const std::exception &e) {
                std::cerr << "scan failed: " << e.what() << '\n';
                status = "{\"state\":\"degraded\"}";
            }
            {
                std::lock_guard<std::mutex> guard(lock);
                health = std::move(status);
            }
            for (int i = 0; i < 10 && active && !stopping; ++i)
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    });
    try {
        iris::ipc::serve([] { return !stopping; },
                         [&] {
                             std::lock_guard<std::mutex> guard(lock);
                             return health;
                         }, [&queries](uint16_t opcode, std::string_view payload) {
                             return queries.run(opcode, payload);
                         });
    } catch (...) {
        active = false;
        writer.join();
        throw;
    }
    active = false;
    writer.join();
    return 0;
} catch (const std::exception &e) {
    std::cerr << "iris-analyzerd: " << e.what() << '\n';
    return 1;
}
