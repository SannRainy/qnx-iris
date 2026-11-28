#pragma once
#include <functional>
#include <string>
namespace iris::ipc {
void serve(const std::function<bool()> &running, const std::function<std::string()> &latest);
std::string fetch_health();
} // namespace iris::ipc
