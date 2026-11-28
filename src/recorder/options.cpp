#include "options.hpp"

#include <cstdlib>
#include <stdexcept>
#ifdef __QNX__
#include <sys/json.h>
#include <memory>
#include <fstream>
#endif

namespace iris {
namespace {
void load_config(const char* filename, Options& o) {
#ifdef __QNX__
    std::unique_ptr<json_decoder_t, decltype(&json_decoder_destroy)> dec(
        json_decoder_create(), json_decoder_destroy);
    auto size = std::filesystem::file_size(filename);
    if (size > 16384) throw std::invalid_argument("recorder config too large");
    std::string contents(size, '\0');
    std::ifstream input(filename, std::ios::binary);
    if (!dec || !input.read(contents.data(), contents.size()) || input.peek() != EOF ||
        contents.find('\0') != std::string::npos ||
        json_decoder_parse_json_str(dec.get(), contents.c_str()) != JSON_DECODER_OK ||
        json_decoder_push_object(dec.get(), nullptr, false) != JSON_DECODER_OK)
        throw std::invalid_argument("invalid recorder config");
    const char* mode = nullptr;
    bool payload = false;
    int pre = 0, post = 0, quota = 0;
    json_decoder_get_string(dec.get(), "capture_mode", &mode, false);
    json_decoder_get_bool(dec.get(), "capture_ipc_payload", &payload, false);
    json_decoder_get_int(dec.get(), "pre_trigger_seconds_target", &pre, false);
    json_decoder_get_int(dec.get(), "post_trigger_seconds", &post, false);
    json_decoder_get_int(dec.get(), "spool_limit_mib", &quota, false);
    json_decoder_push_array(dec.get(), "triggers", false);
    if (json_decoder_get_status(dec.get(), false) != JSON_DECODER_OK ||
        !mode || std::string(mode) != "ring" || payload || pre < 0 ||
        post < 0 || post > 3600 || quota < 1 || quota > 65536)
        throw std::invalid_argument("invalid recorder settings");
    o.pre_target = pre;
    o.post_seconds = post;
    o.quota_mib = quota;
    o.manual = o.crash = false;
    int count = json_decoder_length(dec.get());
    for (int i = 0; i < count; ++i) {
        const char* trigger = nullptr;
        if (json_decoder_get_string(dec.get(), nullptr, &trigger, false) != JSON_DECODER_OK)
            throw std::invalid_argument("invalid trigger");
        std::string name(trigger);
        if (name == "manual") o.manual = true;
        else if (name == "abnormal_exit") o.crash = true;
        else throw std::invalid_argument("unsupported recorder trigger: " + name);
    }
    if (!o.manual && !o.crash) throw std::invalid_argument("empty trigger list");
#else
    (void)filename;
    (void)o;
    throw std::invalid_argument("JSON configuration requires QNX libjson; use CLI options on host");
#endif
}

unsigned number(const char* value, unsigned max) {
    if (!*value || std::string(value).find_first_not_of("0123456789") != std::string::npos)
        throw std::invalid_argument("expected unsigned integer");
    auto n = std::stoul(value);
    if (n > max) throw std::invalid_argument("option exceeds limit");
    return static_cast<unsigned>(n);
}

}

Options options(int argc, char** argv) {
    Options o;
    auto data = std::getenv("IRIS_DATA_DIR");
    o.spool = std::filesystem::path(data ? data : "/var/iris") / "spool";
    if (auto v = std::getenv("IRIS_POST_TRIGGER_SECONDS")) o.post_seconds = number(v, 3600);
    if (auto v = std::getenv("IRIS_SPOOL_LIMIT_MIB")) o.quota_mib = number(v, 65536);
    for (int i = 1; i < argc; ++i) {
        std::string key = argv[i];
        if (++i >= argc) throw std::invalid_argument("missing argument for " + key);
        if (key == "--") { o.workload = &argv[i]; break; }
        if (key == "--config") load_config(argv[i], o);
        else if (key == "--spool") o.spool = argv[i];
        else if (key == "--tracelogger") o.logger = argv[i];
        else if (key == "--post-seconds") o.post_seconds = number(argv[i], 3600);
        else if (key == "--quota-mib") o.quota_mib = number(argv[i], 65536);
        else throw std::invalid_argument("unknown option " + key);
    }
    if (!o.quota_mib || o.spool.empty() || !std::filesystem::path(o.logger).is_absolute())
        throw std::invalid_argument("expected positive quota, spool and absolute logger path");
    return o;
}

}
