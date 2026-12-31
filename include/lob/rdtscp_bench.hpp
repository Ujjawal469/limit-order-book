#pragma once

#include <cstdint>

namespace lob {

struct BenchPercentiles {
  std::uint64_t p50{};
  std::uint64_t p99{};
  std::uint64_t p999{};
};

struct BenchReport {
  bool timer_unavailable{false};
  bool command_failed{false};
  BenchPercentiles add;
  BenchPercentiles cancel;
  BenchPercentiles modify;
};

bool RdtscpAvailable();
BenchReport RunRdtscpBench();

}  // namespace lob
