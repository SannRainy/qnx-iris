#include "../core/analysis.hpp"
#include <iostream>

int main(int argc, char **argv) try {
    if (argc != 2) {
        std::cerr << "usage: iris-trace-parser SEALED_INCIDENT_DIR\n";
        return 2;
    }
    using namespace iris::analysis;
    fs::path path = fs::absolute(argv[1]).lexically_normal();
    if (path.filename().empty()) path = path.parent_path();
    Store store(":memory:");
    store.import(path, decode_native);
    store.write_events(path.filename().string(), std::cout);
    return 0;
} catch (const std::exception &e) {
    std::cerr << "iris-trace-parser: " << e.what() << '\n';
    return 1;
}
