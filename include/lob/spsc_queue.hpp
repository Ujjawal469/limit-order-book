#pragma once

#include "lob/types.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace lob {

enum class QueueCommandKind : std::uint8_t { Add, Cancel, Modify, Reduce };

struct QueueCommand {
  QueueCommandKind kind{QueueCommandKind::Add};
  OrderId id{};
  Side side{Side::Buy};
  Price price{};
  Quantity quantity{};
  TimeInForce time_in_force{TimeInForce::Gtc};
  Price new_price{};
  Quantity new_quantity{};
};

class SpscQueue {
 public:
  static std::optional<SpscQueue> create(std::size_t capacity);

  SpscQueue(const SpscQueue&) = delete;
  SpscQueue& operator=(const SpscQueue&) = delete;
  SpscQueue(SpscQueue&& other) noexcept;
  SpscQueue& operator=(SpscQueue&& other) noexcept;

  void offer(const QueueCommand& command);
  std::optional<QueueCommand> take();
  bool empty() const;
  bool full() const;

 private:
  explicit SpscQueue(std::size_t capacity);

  std::size_t capacity_{0};
  std::size_t mask_{0};
  std::vector<QueueCommand> slots_;
  std::atomic<std::uint64_t> head_{0};
  std::atomic<std::uint64_t> tail_{0};
};

}  // namespace lob
