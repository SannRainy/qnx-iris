#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

namespace iris::analysis {
namespace fs = std::filesystem;
using Number = std::int64_t;
using Maybe = std::optional<Number>;

// index is the callback ordinal in decoder profile v1, before timestamp sorting.
struct Event {
    Number index = 0;
    Maybe ns;
    unsigned cpu = 0;
    std::string type, state;
    Maybe pid, tid, native_key;
    std::string correlation;
    unsigned header = 0, low_cycles = 0;
};
using Events = std::vector<Event>;
using Decoder = Events (*)(const fs::path &);
Number nanoseconds(std::uint64_t cycles, std::uint64_t hz);
Events decode_native(const fs::path &file);

struct Derived {
    Number source;
    Maybe end;
    std::string kind, value;
};
struct Identity {
    Maybe process, thread;
};
struct Timeline {
    std::vector<Identity> instances; // indexed in input order
    std::vector<Derived> findings;
};
Timeline reconstruct(const Events &events);

class Store {
  public:
    explicit Store(const fs::path &database);
    ~Store();
    Store(const Store &) = delete;
    Store &operator=(const Store &) = delete;
    bool import(const fs::path &directory, Decoder decode);
    std::string health();
    void write_events(const std::string &incident, std::ostream &out);

  private:
    struct Impl;
    Impl *impl;
};
} // namespace iris::analysis
