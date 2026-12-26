#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <variant>

namespace {

void ExpectOnlyRejected(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id,
                        lob::RejectReason reason) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_EQ(result.events.size(), 1u);
  const auto* rejected = std::get_if<lob::Rejected>(&result.events.front());
  ASSERT_NE(rejected, nullptr);
  EXPECT_EQ(rejected->order_id, id);
  EXPECT_EQ(rejected->reason, reason);
}

void ExpectFirstCommandSequenceOne(lob::PooledOrderBook& book) {
  const lob::CommandResult result = book.add(1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(result, 1, 1, lob::RejectReason::InvalidQuantity);
}

}  // namespace

TEST(E2St6Create, Ac26InvalidWindowOrZeroMaximumReturnsNoBook) {
  EXPECT_FALSE(
      lob::PooledOrderBook::create(4, 5, 0, 110, lob::PooledOrderBook::LadderKind::Direct)
          .has_value());
  EXPECT_FALSE(
      lob::PooledOrderBook::create(4, 5, 110, 90, lob::PooledOrderBook::LadderKind::Direct)
          .has_value());
  EXPECT_FALSE(
      lob::PooledOrderBook::create(4, 5, 90, 0, lob::PooledOrderBook::LadderKind::Direct)
          .has_value());
  EXPECT_FALSE(
      lob::PooledOrderBook::create(0, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct)
          .has_value());
}

TEST(E2St6Create, Ac26ValidDirectAndEqualBoundRingReturnABook) {
  std::optional<lob::PooledOrderBook> direct =
      lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(direct.has_value());
  ExpectFirstCommandSequenceOne(*direct);

  std::optional<lob::PooledOrderBook> ring =
      lob::PooledOrderBook::create(4, 5, 100, 100, lob::PooledOrderBook::LadderKind::Ring);
  ASSERT_TRUE(ring.has_value());
  ExpectFirstCommandSequenceOne(*ring);
}
