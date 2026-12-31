#include "lob/rdtscp_bench.hpp"

#include "lob/event.hpp"
#include "lob/pooled_order_book.hpp"
#include "lob/types.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

#include <cpuid.h>
#include <x86intrin.h>

namespace lob {
namespace {

constexpr int kWarmup = 1000;
constexpr int kSamples = 10000;
constexpr std::uint64_t kAcceptedLimit = 128;

std::uint64_t StartSample() {
  _mm_lfence();
  unsigned aux = 0;
  return __rdtscp(&aux);
}

std::uint64_t EndSample() {
  unsigned aux = 0;
  const std::uint64_t ticks = __rdtscp(&aux);
  _mm_lfence();
  return ticks;
}

bool RejectedWith(const CommandResult& result, RejectReason reason) {
  for (const Event& event : result.events) {
    if (const auto* rejected = std::get_if<Rejected>(&event)) {
      if (rejected->reason == reason) {
        return true;
      }
    }
  }
  return false;
}

bool TimedCommandFailed(const CommandResult& result) {
  return RejectedWith(result, RejectReason::CapacityExhausted) ||
         RejectedWith(result, RejectReason::PriceOutsideWindow) ||
         std::any_of(result.events.begin(), result.events.end(), [](const Event& event) {
           return std::holds_alternative<Rejected>(event);
         });
}

BenchPercentiles Percentiles(std::vector<std::uint64_t> samples) {
  std::sort(samples.begin(), samples.end());
  BenchPercentiles out;
  out.p50 = samples[4999];
  out.p99 = samples[9899];
  out.p999 = samples[9989];
  return out;
}

struct BenchBook {
  std::optional<PooledOrderBook> book;
  OrderId next_id{1};
  std::uint64_t accepted{0};
  bool failed{false};

  bool Recreate() {
    book = PooledOrderBook::create(64, 128, 90, 110, PooledOrderBook::LadderKind::Direct);
    next_id = 1;
    accepted = 0;
    return book.has_value();
  }

  bool EnsureAddSlot() {
    if (accepted >= kAcceptedLimit) {
      return Recreate();
    }
    return book.has_value();
  }
};

enum class Operation { Add, Cancel, Modify };

bool RunOne(BenchBook& state, Operation operation, bool measure, std::uint64_t& cycles) {
  if (operation == Operation::Modify) {
    const std::uint64_t start = measure ? StartSample() : 0;
    const CommandResult timed = state.book->modify(1, 100, 1);
    const std::uint64_t end = measure ? EndSample() : 0;
    if (TimedCommandFailed(timed)) {
      return false;
    }
    const CommandResult restored = state.book->modify(1, 100, 2);
    if (TimedCommandFailed(restored)) {
      return false;
    }
    cycles = end - start;
    return true;
  }

  if (!state.EnsureAddSlot()) {
    return false;
  }
  const OrderId id = state.next_id;
  if (operation == Operation::Add) {
    const std::uint64_t start = measure ? StartSample() : 0;
    const CommandResult timed = state.book->add(id, Side::Buy, 100, 1, TimeInForce::Gtc);
    const std::uint64_t end = measure ? EndSample() : 0;
    if (TimedCommandFailed(timed)) {
      return false;
    }
    const CommandResult cancelled = state.book->cancel(id);
    if (TimedCommandFailed(cancelled)) {
      return false;
    }
    cycles = end - start;
  } else {
    const CommandResult added = state.book->add(id, Side::Buy, 100, 1, TimeInForce::Gtc);
    if (TimedCommandFailed(added)) {
      return false;
    }
    const std::uint64_t start = measure ? StartSample() : 0;
    const CommandResult timed = state.book->cancel(id);
    const std::uint64_t end = measure ? EndSample() : 0;
    if (TimedCommandFailed(timed)) {
      return false;
    }
    cycles = end - start;
  }
  ++state.next_id;
  ++state.accepted;
  return true;
}

bool Measure(Operation operation, BenchPercentiles& out) {
  BenchBook state;
  if (!state.Recreate()) {
    return false;
  }
  if (operation == Operation::Modify) {
    const CommandResult added = state.book->add(1, Side::Buy, 100, 2, TimeInForce::Gtc);
    if (TimedCommandFailed(added)) {
      return false;
    }
    state.next_id = 2;
    state.accepted = 1;
  }
  std::uint64_t cycles = 0;
  for (int i = 0; i < kWarmup; ++i) {
    if (!RunOne(state, operation, true, cycles)) {
      return false;
    }
  }
  std::vector<std::uint64_t> samples;
  samples.reserve(kSamples);
  for (int i = 0; i < kSamples; ++i) {
    if (!RunOne(state, operation, true, cycles)) {
      return false;
    }
    samples.push_back(cycles);
  }
  out = Percentiles(std::move(samples));
  return true;
}

}  // namespace

bool RdtscpAvailable() {
#if defined(LOB_BENCH_FORCE_NO_RDTSCP)
  return false;
#else
  unsigned eax = 0;
  unsigned ebx = 0;
  unsigned ecx = 0;
  unsigned edx = 0;
  if (!__get_cpuid(0x80000001, &eax, &ebx, &ecx, &edx)) {
    return false;
  }
  return (edx & (1u << 27)) != 0;
#endif
}

BenchReport RunRdtscpBench() {
  BenchReport report;
  if (!RdtscpAvailable()) {
    report.timer_unavailable = true;
    return report;
  }
  if (!Measure(Operation::Add, report.add) || !Measure(Operation::Cancel, report.cancel) ||
      !Measure(Operation::Modify, report.modify)) {
    report.command_failed = true;
  }
  return report;
}

}  // namespace lob
