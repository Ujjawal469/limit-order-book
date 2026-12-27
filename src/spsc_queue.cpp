#include "lob/spsc_queue.hpp"

#include <chrono>
#include <thread>
#include <utility>

namespace lob {

std::optional<SpscQueue> SpscQueue::create(std::size_t capacity) {
  if (capacity == 0 || (capacity & (capacity - 1)) != 0) {
    return std::nullopt;
  }
  return SpscQueue(capacity);
}

SpscQueue::SpscQueue(std::size_t capacity)
    : capacity_(capacity), mask_(capacity - 1), slots_(capacity) {}

SpscQueue::SpscQueue(SpscQueue&& other) noexcept
    : capacity_(other.capacity_),
      mask_(other.mask_),
      slots_(std::move(other.slots_)),
      head_(other.head_.load(std::memory_order_relaxed)),
      tail_(other.tail_.load(std::memory_order_relaxed)) {
  other.capacity_ = 0;
  other.mask_ = 0;
}

SpscQueue& SpscQueue::operator=(SpscQueue&& other) noexcept {
  if (this != &other) {
    capacity_ = other.capacity_;
    mask_ = other.mask_;
    slots_ = std::move(other.slots_);
    head_.store(other.head_.load(std::memory_order_relaxed), std::memory_order_relaxed);
    tail_.store(other.tail_.load(std::memory_order_relaxed), std::memory_order_relaxed);
    other.capacity_ = 0;
    other.mask_ = 0;
  }
  return *this;
}

void SpscQueue::offer(const QueueCommand& command) {
  const std::uint64_t tail = tail_.load(std::memory_order_relaxed);
  while (tail - head_.load(std::memory_order_acquire) >= capacity_) {
    std::this_thread::sleep_for(std::chrono::microseconds(50));
  }
  slots_[static_cast<std::size_t>(tail) & mask_] = command;
  tail_.store(tail + 1, std::memory_order_release);
}

std::optional<QueueCommand> SpscQueue::take() {
  const std::uint64_t head = head_.load(std::memory_order_relaxed);
  if (head == tail_.load(std::memory_order_acquire)) {
    return std::nullopt;
  }
  const QueueCommand command = slots_[static_cast<std::size_t>(head) & mask_];
  head_.store(head + 1, std::memory_order_release);
  return command;
}

bool SpscQueue::empty() const {
  return head_.load(std::memory_order_acquire) == tail_.load(std::memory_order_acquire);
}

bool SpscQueue::full() const {
  const std::uint64_t head = head_.load(std::memory_order_acquire);
  const std::uint64_t tail = tail_.load(std::memory_order_acquire);
  return tail - head >= capacity_;
}

}  // namespace lob
