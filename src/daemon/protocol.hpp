#pragma once
#include <cstdint>
#include <string>
#include <stdexcept>
#include <string_view>

namespace iris::ipc {
constexpr size_t header_size = 16, max_payload = 65536;
constexpr uint16_t get_health = 1;
struct Frame {
    uint16_t opcode;
    uint32_t request;
    std::string payload;
};
class Error : public std::runtime_error {
  public:
    Error(int value, const char *what) : std::runtime_error(what), code(value) {}
    int code;
};
std::string encode(const Frame &frame);
Frame decode(std::string_view wire);
Frame health_request(std::string_view wire, bool authorized, const std::string &snapshot);
} // namespace iris::ipc
