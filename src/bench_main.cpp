#include "lob/rdtscp_bench.hpp"

#include <iostream>

namespace {

void PrintLine(const char* name, const lob::BenchPercentiles& values) {
  std::cout << name << " p50 " << values.p50 << " p99 " << values.p99 << " p99.9 " << values.p999
            << "\n";
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 1) {
    std::cerr << "usage: bench\n";
    return 1;
  }
  (void)argv;
  if (!lob::RdtscpAvailable()) {
    std::cout << "rdtscp unavailable\n";
    return 1;
  }
  const lob::BenchReport report = lob::RunRdtscpBench();
  if (report.timer_unavailable) {
    std::cout << "rdtscp unavailable\n";
    return 1;
  }
  if (report.command_failed) {
    return 1;
  }
  PrintLine("add", report.add);
  PrintLine("cancel", report.cancel);
  PrintLine("modify", report.modify);
  return 0;
}
