#include "lob/perf_counters.hpp"

#include <iostream>
#include <string>

namespace {

void PrintLine(const char* name, const lob::PerfCounts& counts) {
  std::cout << name << " cycles " << counts.cycles << " instructions " << counts.instructions
            << " cache-misses " << counts.cache_misses << " branch-misses " << counts.branch_misses
            << "\n";
}

}  // namespace

int main(int argc, char** argv) {
  if (argc == 3 && std::string(argv[1]) == "--measure") {
    return lob::RunCounterOperation(argv[2]) ? 0 : 1;
  }
  if (argc != 1) {
    std::cerr << "usage: counters\n";
    return 1;
  }
  const lob::PerfReport report = lob::CollectPerfCounters(argv[0]);
  if (report.command_failed) {
    return 1;
  }
  if (!report.collected) {
    std::cout << "perf counters could not be collected\n";
    return 0;
  }
  PrintLine("add", report.add);
  PrintLine("cancel", report.cancel);
  PrintLine("modify", report.modify);
  return 0;
}
