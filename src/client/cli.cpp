#include "client.hpp"
#include <cerrno>
#include <charconv>
#include <iostream>
#include <set>
#include <system_error>

namespace {
using namespace iris;
constexpr auto usage = R"(usage: irisctl [--db FILE | --offline DIR] COMMAND [--json]
  status
  incidents list [--after-id ID] [--limit N]
  incidents show ID
  events|timeline|ipc ID [--from NS] [--to NS] [--cpu N] [--pid N] [--tid N]
                         [--type TYPE] [--after-ts NS --after-seq N] [--limit N]
  bundle import DIR   (requires --db FILE and the native QNX parser)
All successful commands emit JSON.)";

[[noreturn]] void bad(const std::string &why) { throw std::invalid_argument(why); }

int exit_code(int code) {
    if (code == EACCES || code == EPERM) return 4;
    if (code == ENOSYS || code == ENOTSUP || code == ETIMEDOUT || code == EBUSY ||
        code == ESRCH || code == EPIPE || code == ECONNRESET || code == ECONNREFUSED || code == EBADF) return 3;
    return 5;
}

int run(int argc, char **argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        std::cout << usage << '\n';
        return 0;
    }
    int i = 1;
    auto take = [&]() -> std::string {
        if (i >= argc) bad("missing argument");
        std::string value = argv[i++];
        if (value.empty() || value.rfind("--", 0) == 0) bad("missing argument");
        return value;
    };
    client::Source source;
    if (i < argc && std::string_view(argv[i]) == "--db") { ++i; source.database = take(); }
    else if (i < argc && std::string_view(argv[i]) == "--offline") { ++i; source.bundle = take(); }
    auto cmd = take();
    client::Request request;
    uint16_t op = 0;
    std::string bundle;
    if (cmd == "status") op = ipc::get_health;
    else if (cmd == "incidents") {
        auto action = take();
        if (action == "list") op = ipc::list_incidents;
        else if (action == "show") { op = ipc::get_incident; request.incident = take(); }
        else bad("unknown incidents command");
    } else if (cmd == "events" || cmd == "timeline" || cmd == "ipc") {
        op = cmd == "events" ? ipc::get_events : cmd == "timeline" ? ipc::get_timeline : ipc::get_ipc;
        request.incident = take();
    } else if (cmd == "bundle" && take() == "import") {
        if (source.database.empty()) bad("bundle import requires --db FILE");
        bundle = take();
    } else bad("unknown command");

    const bool rows = op == ipc::get_events || op == ipc::get_timeline || op == ipc::get_ipc;
    auto number = [&](analysis::Number min) {
        auto s = take();
        analysis::Number n;
        auto end = s.data() + s.size();
        auto result = std::from_chars(s.data(), end, n);
        if (result.ec != std::errc{} || result.ptr != end || n < min) bad("invalid number: " + s);
        return n;
    };
    std::set<std::string> seen;
    while (i < argc) {
        std::string flag = argv[i++];
        if (!seen.insert(flag).second) bad("duplicate option: " + flag);
        if (flag == "--json") continue;
        if (flag == "--limit" && (rows || op == ipc::list_incidents)) {
            auto n = number(1);
            if (n > 64) bad("limit must be between 1 and 64");
            request.limit = static_cast<int>(n);
        } else if (flag == "--after-id" && op == ipc::list_incidents) request.after_id = take();
        else if (flag == "--type" && rows) request.type = take();
        else if (rows) {
            auto *n = flag == "--from" ? &request.from : flag == "--to" ? &request.to :
                      flag == "--after-ts" ? &request.after_ts : flag == "--after-seq" ? &request.after_seq :
                      flag == "--cpu" ? &request.cpu : flag == "--pid" ? &request.pid : flag == "--tid" ? &request.tid : nullptr;
            if (!n) bad("unknown option: " + flag);
            *n = number(flag == "--after-ts" ? -1 : 0);
        } else bad("unknown option: " + flag);
    }
    if (bool(request.after_ts) != bool(request.after_seq)) bad("provide both cursor fields");
    if (request.from && request.to && *request.from > *request.to) bad("inverted time window");
    if (!bundle.empty()) {
        bool imported = client::import_bundle(source.database, bundle);
        std::cout << (imported ? "{\"imported\":true}" : "{\"imported\":false}") << '\n';
    } else {
        client::Client service(source);
        auto result = service.query(op, request);
        std::cout << result << '\n';
    }
    return std::cout ? 0 : 5;
}
} // namespace

int main(int argc, char **argv) try {
    return run(argc, argv);
} catch (const std::invalid_argument &e) {
    std::cerr << "irisctl: " << e.what() << '\n' << usage << '\n';
    return 2;
} catch (const iris::ipc::Error &e) {
    std::cerr << "irisctl: " << e.what() << '\n';
    return e.code == EINVAL ? 2 : exit_code(e.code);
} catch (const std::system_error &e) {
    std::cerr << "irisctl: " << e.what() << '\n';
    const auto code = e.code().value();
    return code == ENOENT && std::string_view(e.what()).rfind("name_open", 0) == 0 ? 3 : exit_code(code);
} catch (const std::exception &e) {
    std::cerr << "irisctl: " << e.what() << '\n';
    return 5;
}
