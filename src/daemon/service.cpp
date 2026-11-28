#include "service.hpp"
#include "protocol.hpp"
#include <stdexcept>
#ifdef __QNX__
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <unistd.h>
#include <array>
#include <cerrno>
#include <cstring>
#include <system_error>

namespace iris::ipc {
namespace {
constexpr const char *service = "iris.analysis";
void timeout(int states, uint64_t nanos) {
    if (TimerTimeout(CLOCK_MONOTONIC, states, nullptr, &nanos, nullptr) == -1)
        throw std::system_error(errno, std::generic_category(), "TimerTimeout");
}
} // namespace
void serve(const std::function<bool()> &running, const std::function<std::string()> &latest) {
    // Requests are synchronous snapshots. Let the kernel release a timed-out
    // sender even if the server is suspended after receiving its message.
    int channel = ChannelCreate(_NTO_CHF_DISCONNECT);
    if (channel == -1) throw std::system_error(errno, std::generic_category(), "ChannelCreate");
    auto *dispatch = dispatch_create_channel(channel, 0);
    if (!dispatch) {
        auto error = errno;
        ChannelDestroy(channel);
        throw std::system_error(error, std::generic_category(), "dispatch_create_channel");
    }
    auto *a = name_attach(dispatch, service, 0);
    if (!a) {
        auto error = errno;
        dispatch_destroy(dispatch);
        throw std::system_error(error, std::generic_category(), "name_attach");
    }
    struct Cleanup {
        name_attach_t *a;
        ~Cleanup() { name_detach(a, 0); }
    } cleanup{a};
    std::string buf(header_size + max_payload, '\0');
    while (running()) {
        struct _msg_info info{};
        timeout(_NTO_TIMEOUT_RECEIVE, 200000000);
        auto id = MsgReceive(a->chid, buf.data(), buf.size(), &info);
        if (id == -1) {
            if (errno == ETIMEDOUT || errno == EINTR) continue;
            throw std::system_error(errno, std::generic_category(), "MsgReceive");
        }
        if (!id) {
            struct _pulse p{};
            std::memcpy(&p, buf.data(), sizeof(p));
            if (p.code == _PULSE_CODE_DISCONNECT) ConnectDetach(p.scoid);
            continue;
        }
        if (info.srcmsglen != info.msglen || info.msglen > buf.size()) {
            MsgError(id, EMSGSIZE);
            continue;
        }
        struct _client_info client{};
        bool allowed = ConnectClientInfo(info.scoid, &client, 0) == 0 && client.cred.euid == geteuid();
        try {
            auto reply =
                encode(health_request(std::string_view(buf.data(), info.msglen), allowed, latest()));
            MsgReply(id, reply.size(), reply.data(), reply.size());
        } catch (const Error &e) {
            MsgError(id, e.code);
        }
    }
}
std::string fetch_health() {
    timeout(_NTO_TIMEOUT_SEND | _NTO_TIMEOUT_REPLY, 1000000000);
    int coid = name_open(service, _NAME_FLAG_COF_CLOEXEC);
    if (coid < 0) throw std::system_error(errno, std::generic_category(), "name_open");
    struct Cleanup {
        int id;
        ~Cleanup() { name_close(id); }
    } cleanup{coid};
    auto wire = encode({get_health, 1, "{}"});
    std::string buf(header_size + max_payload, '\0');
    timeout(_NTO_TIMEOUT_SEND | _NTO_TIMEOUT_REPLY, 1000000000);
    int n = MsgSend(coid, wire.data(), wire.size(), buf.data(), buf.size());
    if (n < 0) throw std::system_error(errno, std::generic_category(), "MsgSend");
    if (size_t(n) > buf.size()) throw Error(EMSGSIZE, "oversized reply");
    auto f = decode(std::string_view(buf.data(), n));
    if (f.request != 1 || f.opcode != get_health) throw Error(EINVAL, "reply mismatch");
    return f.payload;
}
} // namespace iris::ipc
#else
namespace iris::ipc {
void serve(const std::function<bool()> &, const std::function<std::string()> &) {
    throw std::runtime_error("native service requires QNX; use --once for a spool scan");
}
std::string fetch_health() { throw std::runtime_error("native service requires QNX"); }
} // namespace iris::ipc
#endif
