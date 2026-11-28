#include "protocol.hpp"
#include <cerrno>

namespace iris::ipc {
namespace {
void put(std::string &wire, uint32_t n, unsigned bytes) {
    while (bytes)
        wire += static_cast<char>(n >> (8 * --bytes));
}
uint32_t get(std::string_view s) {
    uint32_t n = 0;
    for (unsigned char b : s)
        n = (n << 8) | b;
    return n;
}
} // namespace
std::string encode(const Frame &f) {
    if (f.payload.size() > max_payload) throw Error(EMSGSIZE, "oversized payload");
    std::string packet = "IR";
    put(packet, 1, 2);
    put(packet, f.opcode, 2);
    put(packet, 0, 2);
    put(packet, f.request, 4);
    put(packet, f.payload.size(), 4);
    packet += f.payload;
    return packet;
}
Frame decode(std::string_view wire) {
    if (wire.size() < header_size || wire.substr(0, 2) != "IR") throw Error(EINVAL, "invalid header");
    if (get(wire.substr(2, 2)) != 1) throw Error(ENOTSUP, "unsupported version");
    if (get(wire.substr(6, 2))) throw Error(EINVAL, "unknown flags");
    auto bytes = get(wire.substr(12, 4));
    if (bytes > max_payload || bytes != wire.size() - header_size)
        throw Error(EMSGSIZE, "invalid length");
    return {static_cast<uint16_t>(get(wire.substr(4, 2))), get(wire.substr(8, 4)),
            std::string(wire.substr(header_size))};
}

Frame health_request(std::string_view wire, bool authorized, const std::string &snapshot) {
    if (!authorized) throw Error(EACCES, "access denied");
    auto f = decode(wire);
    if (f.opcode != get_health) throw Error(ENOTSUP, "unsupported operation");
    auto s = std::string_view(f.payload);
    auto next = [&](char c) {
        auto i = s.find_first_not_of(" \t\r\n");
        if (i == s.npos || s[i] != c) throw Error(EINVAL, "expected empty JSON object");
        s.remove_prefix(i + 1);
    };
    next('{');
    next('}');
    if (s.find_first_not_of(" \t\r\n") != s.npos) throw Error(EINVAL, "trailing data");
    f.payload = snapshot;
    return f;
}
} // namespace iris::ipc
