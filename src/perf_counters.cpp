#include "lob/perf_counters.hpp"

#include "lob/event.hpp"
#include "lob/pooled_order_book.hpp"
#include "lob/types.hpp"

#include <cstdint>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

namespace lob {
namespace {

constexpr int kWarmup = 1000;
constexpr int kSamples = 10000;
constexpr std::uint64_t kAcceptedLimit = 128;

bool CommandFailed(const CommandResult& result) {
  for (const Event& event : result.events) {
    if (std::holds_alternative<Rejected>(event)) {
      return true;
    }
  }
  return false;
}

struct CounterBook {
  std::optional<PooledOrderBook> book;
  OrderId next_id{1};
  std::uint64_t accepted{0};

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

bool ParseOperation(const std::string& name, Operation& operation) {
  if (name == "add") {
    operation = Operation::Add;
    return true;
  }
  if (name == "cancel") {
    operation = Operation::Cancel;
    return true;
  }
  if (name == "modify") {
    operation = Operation::Modify;
    return true;
  }
  return false;
}

bool RunOne(CounterBook& state, Operation operation) {
  if (operation == Operation::Modify) {
    if (CommandFailed(state.book->modify(1, 100, 1))) {
      return false;
    }
    return !CommandFailed(state.book->modify(1, 100, 2));
  }
  if (!state.EnsureAddSlot()) {
    return false;
  }
  const OrderId id = state.next_id;
  if (operation == Operation::Add) {
    if (CommandFailed(state.book->add(id, Side::Buy, 100, 1, TimeInForce::Gtc))) {
      return false;
    }
    if (CommandFailed(state.book->cancel(id))) {
      return false;
    }
  } else {
    if (CommandFailed(state.book->add(id, Side::Buy, 100, 1, TimeInForce::Gtc))) {
      return false;
    }
    if (CommandFailed(state.book->cancel(id))) {
      return false;
    }
  }
  ++state.next_id;
  ++state.accepted;
  return true;
}

bool RunOperationBody(Operation operation, bool pause_before_measured) {
  CounterBook state;
  if (!state.Recreate()) {
    return false;
  }
  if (operation == Operation::Modify) {
    if (CommandFailed(state.book->add(1, Side::Buy, 100, 2, TimeInForce::Gtc))) {
      return false;
    }
    state.next_id = 2;
    state.accepted = 1;
  }
  for (int i = 0; i < kWarmup; ++i) {
    if (!RunOne(state, operation)) {
      return false;
    }
  }
  if (pause_before_measured) {
    raise(SIGSTOP);
  }
  for (int i = 0; i < kSamples; ++i) {
    if (!RunOne(state, operation)) {
      return false;
    }
  }
  return true;
}

bool ParseCounts(const std::string& path, PerfCounts& counts) {
  std::ifstream in(path);
  if (!in) {
    return false;
  }
  bool saw_cycles = false;
  bool saw_instructions = false;
  bool saw_cache = false;
  bool saw_branch = false;
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty() || line[0] == '#') {
      continue;
    }
    std::stringstream row(line);
    std::string value;
    std::string unused;
    std::string event;
    if (!std::getline(row, value, ',')) {
      continue;
    }
    std::getline(row, unused, ',');
    std::getline(row, event, ',');
    if (value.empty() || value[0] == '<') {
      return false;
    }
    std::uint64_t parsed = 0;
    try {
      parsed = std::stoull(value);
    } catch (...) {
      return false;
    }
    if (event == "cycles") {
      counts.cycles = parsed;
      saw_cycles = true;
    } else if (event == "instructions") {
      counts.instructions = parsed;
      saw_instructions = true;
    } else if (event == "cache-misses") {
      counts.cache_misses = parsed;
      saw_cache = true;
    } else if (event == "branch-misses") {
      counts.branch_misses = parsed;
      saw_branch = true;
    }
  }
  return saw_cycles && saw_instructions && saw_cache && saw_branch;
}

bool CollectOne(const std::string& operation, PerfCounts& counts) {
  int ready[2];
  if (pipe(ready) != 0) {
    return false;
  }
  const pid_t child = fork();
  if (child < 0) {
    return false;
  }
  if (child == 0) {
    close(ready[0]);
    Operation parsed = Operation::Add;
    if (!ParseOperation(operation, parsed)) {
      _exit(2);
    }
    CounterBook state;
    if (!state.Recreate()) {
      _exit(2);
    }
    if (parsed == Operation::Modify) {
      if (CommandFailed(state.book->add(1, Side::Buy, 100, 2, TimeInForce::Gtc))) {
        _exit(2);
      }
      state.next_id = 2;
      state.accepted = 1;
    }
    for (int i = 0; i < kWarmup; ++i) {
      if (!RunOne(state, parsed)) {
        _exit(2);
      }
    }
    const char signal_ready = '1';
    if (write(ready[1], &signal_ready, 1) != 1) {
      _exit(2);
    }
    close(ready[1]);
    raise(SIGSTOP);
    for (int i = 0; i < kSamples; ++i) {
      if (!RunOne(state, parsed)) {
        _exit(2);
      }
    }
    _exit(0);
  }

  close(ready[1]);
  char signal_ready = 0;
  if (read(ready[0], &signal_ready, 1) != 1) {
    close(ready[0]);
    kill(child, SIGKILL);
    waitpid(child, nullptr, 0);
    return false;
  }
  close(ready[0]);

  int status = 0;
  if (waitpid(child, &status, WUNTRACED) < 0 || !WIFSTOPPED(status)) {
    kill(child, SIGKILL);
    waitpid(child, nullptr, 0);
    return false;
  }

  const std::string out_path = std::string("/tmp/lob_perf_") + operation + ".csv";
  const pid_t perf = fork();
  if (perf < 0) {
    kill(child, SIGKILL);
    waitpid(child, nullptr, 0);
    return false;
  }
  if (perf == 0) {
    const std::string pid = std::to_string(child);
    execlp("perf", "perf", "stat", "-x,", "-o", out_path.c_str(), "-e",
           "cycles,instructions,cache-misses,branch-misses", "-p", pid.c_str(),
           static_cast<char*>(nullptr));
    _exit(127);
  }

  kill(child, SIGCONT);
  int child_status = 0;
  waitpid(child, &child_status, 0);
  int perf_status = 0;
  waitpid(perf, &perf_status, 0);
  if (!WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0) {
    return false;
  }
  if (!WIFEXITED(perf_status) || WEXITSTATUS(perf_status) != 0) {
    return false;
  }
  return ParseCounts(out_path, counts);
}

}  // namespace

bool RunCounterOperation(const std::string& operation) {
  Operation parsed = Operation::Add;
  if (!ParseOperation(operation, parsed)) {
    return false;
  }
  return RunOperationBody(parsed, false);
}

PerfReport CollectPerfCounters(const std::string& executable) {
  PerfReport report;
  (void)executable;
  (void)executable;
  if (!CollectOne("add", report.add) || !CollectOne("cancel", report.cancel) ||
      !CollectOne("modify", report.modify)) {
    report.collected = false;
    return report;
  }
  report.collected = true;
  return report;
}

}  // namespace lob
