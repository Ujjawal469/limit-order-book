#include "lob/spsc_queue.hpp"

#include <gtest/gtest.h>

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

}  // namespace

TEST(E3St7Queue, Ac32NewQueueIsEmpty) {
  auto queue = lob::SpscQueue::create(4);
  ASSERT_TRUE(queue.has_value());
  EXPECT_TRUE(queue->empty());
  EXPECT_FALSE(queue->full());
  EXPECT_FALSE(queue->take().has_value());
  EXPECT_TRUE(queue->empty());
}

TEST(E3St7Queue, Ac33BadCapacityCreatesNoQueue) {
  EXPECT_FALSE(lob::SpscQueue::create(0).has_value());
  EXPECT_FALSE(lob::SpscQueue::create(3).has_value());
}

TEST(E3St7Queue, Ac34AddCrossesTheQueue) {
  auto queue = lob::SpscQueue::create(4);
  ASSERT_TRUE(queue.has_value());
  queue->offer(MakeAdd(1));
  const auto taken = queue->take();
  ASSERT_TRUE(taken.has_value());
  EXPECT_EQ(taken->kind, lob::QueueCommandKind::Add);
  EXPECT_EQ(taken->id, 1u);
  EXPECT_EQ(taken->side, lob::Side::Buy);
  EXPECT_EQ(taken->price, 100);
  EXPECT_EQ(taken->quantity, 10u);
  EXPECT_EQ(taken->time_in_force, lob::TimeInForce::Gtc);
  EXPECT_TRUE(queue->empty());
}

TEST(E3St7Queue, Ac35CancelCrossesTheQueue) {
  auto queue = lob::SpscQueue::create(4);
  ASSERT_TRUE(queue.has_value());
  lob::QueueCommand command;
  command.kind = lob::QueueCommandKind::Cancel;
  command.id = 1;
  queue->offer(command);
  const auto taken = queue->take();
  ASSERT_TRUE(taken.has_value());
  EXPECT_EQ(taken->kind, lob::QueueCommandKind::Cancel);
  EXPECT_EQ(taken->id, 1u);
}

TEST(E3St7Queue, Ac36ModifyCrossesTheQueue) {
  auto queue = lob::SpscQueue::create(4);
  ASSERT_TRUE(queue.has_value());
  lob::QueueCommand command;
  command.kind = lob::QueueCommandKind::Modify;
  command.id = 1;
  command.new_price = 101;
  command.new_quantity = 8;
  queue->offer(command);
  const auto taken = queue->take();
  ASSERT_TRUE(taken.has_value());
  EXPECT_EQ(taken->kind, lob::QueueCommandKind::Modify);
  EXPECT_EQ(taken->id, 1u);
  EXPECT_EQ(taken->new_price, 101);
  EXPECT_EQ(taken->new_quantity, 8u);
}

TEST(E3St7Queue, Ac43FullAndEmptyReports) {
  auto queue = lob::SpscQueue::create(4);
  ASSERT_TRUE(queue.has_value());
  EXPECT_TRUE(queue->empty());
  EXPECT_FALSE(queue->full());
  queue->offer(MakeAdd(1));
  queue->offer(MakeAdd(2));
  queue->offer(MakeAdd(3));
  queue->offer(MakeAdd(4));
  EXPECT_TRUE(queue->full());
  EXPECT_FALSE(queue->empty());
  ASSERT_TRUE(queue->take().has_value());
  EXPECT_FALSE(queue->empty());
  EXPECT_FALSE(queue->full());
  queue->offer(MakeAdd(5));
  ASSERT_TRUE(queue->take().has_value());
  ASSERT_TRUE(queue->take().has_value());
  ASSERT_TRUE(queue->take().has_value());
  ASSERT_TRUE(queue->take().has_value());
  EXPECT_TRUE(queue->empty());
  EXPECT_FALSE(queue->full());
}
