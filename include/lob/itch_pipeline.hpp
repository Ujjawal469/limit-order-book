#pragma once

#include "lob/mold_udp64_receiver.hpp"
#include "lob/pooled_order_book.hpp"
#include "lob/spsc_queue.hpp"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace lob {

class ItchPipeline {
 public:
  ItchPipeline(PooledOrderBook& book, std::string symbol, std::size_t capacity, int ingress_core,
               int matcher_core);
  ~ItchPipeline();

  ItchPipeline(const ItchPipeline&) = delete;
  ItchPipeline& operator=(const ItchPipeline&) = delete;

  bool start_buffer(const std::vector<std::uint8_t>& bytes);
  bool start_file(const std::string& path);
  bool bind_multicast(const std::string& group, std::uint16_t port, const std::string& iface);
  bool start_live();
  void stop();

  std::vector<PacketResult> results() const;
  bool ingress_pinned_only(int core) const;
  bool matcher_pinned_only(int core) const;
  bool joined() const;

 private:
  enum class InputKind { None, Buffer, File, Live };

  bool start_threads();
  void ingress_main();
  void matcher_main();
  bool pin_current(int core, std::atomic<bool>& pinned_only);
  void apply_bytes(const std::vector<std::uint8_t>& bytes, bool one_packet);
  PacketResult translate_packet(std::uint64_t sequence, std::uint16_t count,
                                const std::vector<std::vector<std::uint8_t>>& messages);
  void apply_command(const QueueCommand& command);
  bool open_socket(const std::string& group, std::uint16_t port, const std::string& iface);

  PooledOrderBook& book_;
  std::string symbol_;
  std::size_t capacity_;
  int ingress_core_;
  int matcher_core_;
  std::optional<SpscQueue> queue_;
  InputKind input_{InputKind::None};
  std::vector<std::uint8_t> bytes_;
  std::string path_;
  int socket_fd_{-1};
  std::optional<std::uint64_t> expected_;
  std::thread ingress_;
  std::thread matcher_;
  std::atomic<bool> stop_{false};
  std::atomic<bool> ingress_done_{false};
  std::atomic<bool> ingress_pinned_{false};
  std::atomic<bool> matcher_pinned_{false};
  std::atomic<bool> pin_failed_{false};
  std::atomic<bool> joined_{true};
  mutable std::mutex results_mutex_;
  std::vector<PacketResult> results_;
};

}  // namespace lob
