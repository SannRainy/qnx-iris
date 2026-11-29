#pragma once
#include "protocol.hpp"
#include <functional>
#include <string>
namespace iris::ipc {
void serve(const std::function<bool()> &running, const std::function<std::string()> &latest,
           const std::function<std::string(uint16_t, std::string_view)> &query);
std::string fetch(uint16_t opcode, const std::string &payload);
std::string fetch_health();
} // namespace iris::ipc
