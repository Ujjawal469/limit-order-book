#include "lob/spsc_queue.hpp"

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <thread>

namespace {

lob::QueueCommand MakeAdd(lob::OrderId id) {
  lob::QueueCommand command;
  command.kind = lob::QueueCommandKind::Add;
  command.id = id;
  command.side = lob::Side::Buy;
  command.price = 100;
  command.quantity = 10;
  command.time_in_force = lob::TimeInForce::Gtc;
  return command;
}

lob::QueueCommand MakeCancel(lob::OrderId id) {
  lob::QueueCommand command;
  command.kind = lob::QueueCommandKind::Cancel;
  command.id = id;
  return command;
}

}  // namespace

TEST(E3St8Wait, Ac37CommandsLeaveInOfferOrder) {
  auto queue = lob::SpscQueue::create(4);
  ASSERT_TRUE(queue.has_value());
  queue->offer(MakeAdd(1));
  queue->offer(MakeCancel(1));
  const auto first = queue->take();
  const auto second = queue->take();
  ASSERT_TRUE(first.has_value());
  ASSERT_TRUE(second.has_value());
  EXPECT_EQ(first->kind, lob::QueueCommandKind::Add);
  EXPECT_EQ(first->id, 1u);
  EXPECT_EQ(second->kind, lob::QueueCommandKind::Cancel);
  EXPECT_EQ(second->id, 1u);
}

TEST(E3St8Wait, Ac38FullQueueWaitsAndDropsNothing) {
  auto queue = lob::SpscQueue::create(4);
  ASSERT_TRUE(queue.has_value());
  queue->offer(MakeAdd(1));
  queue->offer(MakeAdd(2));
  queue->offer(MakeAdd(3));
  queue->offer(MakeAdd(4));
  EXPECT_TRUE(queue->full());
  std::atomic<bool> finished{false};
  std::thread producer([&] {
    queue->offer(MakeAdd(5));
    finished.store(true);
  });
  std::this_thread::sleep_for(std::chrono::milliseconds(20));
  EXPECT_FALSE(finished.load());
  EXPECT_TRUE(queue->full());
  const auto first = queue->take();
  ASSERT_TRUE(first.has_value());
  EXPECT_EQ(first->id, 1u);
  producer.join();
  EXPECT_TRUE(finished.load());
  const auto second = queue->take();
  const auto third = queue->take();
  const auto fourth = queue->take();
  const auto fifth = queue->take();
  ASSERT_TRUE(second.has_value());
  ASSERT_TRUE(third.has_value());
  ASSERT_TRUE(fourth.has_value());
  ASSERT_TRUE(fifth.has_value());
  EXPECT_EQ(second->id, 2u);
  EXPECT_EQ(third->id, 3u);
  EXPECT_EQ(fourth->id, 4u);
  EXPECT_EQ(fifth->id, 5u);
  EXPECT_TRUE(queue->empty());
}

TEST(E3St8Wait, Ac39WorkedTrace) {
  EXPECT_FALSE(lob::SpscQueue::create(3).has_value());
  auto queue = lob::SpscQueue::create(4);
  ASSERT_TRUE(queue.has_value());
  EXPECT_FALSE(queue->take().has_value());
  queue->offer(MakeAdd(1));
  const auto add = queue->take();
  ASSERT_TRUE(add.has_value());
  EXPECT_EQ(add->kind, lob::QueueCommandKind::Add);
  EXPECT_EQ(add->id, 1u);
  EXPECT_EQ(add->price, 100);
  EXPECT_EQ(add->quantity, 10u);
  queue->offer(MakeCancel(1));
  const auto cancel = queue->take();
  ASSERT_TRUE(cancel.has_value());
  EXPECT_EQ(cancel->kind, lob::QueueCommandKind::Cancel);
  EXPECT_EQ(cancel->id, 1u);
  queue->offer(MakeAdd(1));
  queue->offer(MakeAdd(2));
  queue->offer(MakeAdd(3));
  queue->offer(MakeAdd(4));
  EXPECT_TRUE(queue->full());
  std::atomic<bool> finished{false};
  std::thread producer([&] {
    queue->offer(MakeAdd(5));
    finished.store(true);
  });
  std::this_thread::sleep_for(std::chrono::milliseconds(20));
  EXPECT_FALSE(finished.load());
  const auto first = queue->take();
  ASSERT_TRUE(first.has_value());
  EXPECT_EQ(first->id, 1u);
  producer.join();
  EXPECT_TRUE(finished.load());
  EXPECT_EQ(queue->take()->id, 2u);
  EXPECT_EQ(queue->take()->id, 3u);
  EXPECT_EQ(queue->take()->id, 4u);
  EXPECT_EQ(queue->take()->id, 5u);
}
