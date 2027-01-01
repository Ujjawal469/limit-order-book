#pragma once

#include <cstdint>
#include <string>

namespace lob {

struct PerfCounts {
  std::uint64_t cycles{};
  std::uint64_t instructions{};
  std::uint64_t cache_misses{};
  std::uint64_t branch_misses{};
};

struct PerfReport {
  bool collected{false};
  bool command_failed{false};
  PerfCounts add;
  PerfCounts cancel;
  PerfCounts modify;
};

bool RunCounterOperation(const std::string& operation);
PerfReport CollectPerfCounters(const std::string& executable);

}  // namespace lob
