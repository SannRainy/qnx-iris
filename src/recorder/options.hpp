#pragma once

#include <filesystem>
#include <string>

namespace iris {
struct Options {
    std::filesystem::path spool;
    std::string logger = "/system/bin/tracelogger";
    unsigned post_seconds = 5;
    unsigned quota_mib = 256;
    bool manual = true;
    bool crash = true;
    unsigned pre_target = 30;
    char** workload = nullptr;
};

Options options(int argc, char** argv);
}
