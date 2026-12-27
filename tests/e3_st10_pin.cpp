#include "lob/itch_pipeline.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

TEST(E3St10Pin, Ac44BadCapacityStartsNoPipeline) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchPipeline pipeline(*book, "S", 3, 0, 1);
  EXPECT_FALSE(pipeline.start_buffer({}));
  EXPECT_EQ(book->total_resting_orders(), 0u);
  const auto added = book->add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_EQ(added.sequence, 1u);
}

TEST(E3St10Pin, Ac50EachThreadIsPinnedToItsCore) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchPipeline pipeline(*book, "S", 4, 0, 1);
  ASSERT_TRUE(pipeline.start_buffer({}));
  EXPECT_TRUE(pipeline.ingress_pinned_only(0));
  EXPECT_TRUE(pipeline.matcher_pinned_only(1));
  pipeline.stop();
  EXPECT_TRUE(pipeline.joined());
}

TEST(E3St10Pin, Ac51StopJoinsBothThreads) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchPipeline pipeline(*book, "S", 4, 0, 1);
  ASSERT_TRUE(pipeline.start_buffer({}));
  pipeline.stop();
  EXPECT_TRUE(pipeline.joined());
  EXPECT_EQ(book->total_resting_orders(), 0u);
}
