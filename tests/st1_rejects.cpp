#include "lob/order_book.hpp"

#include <gtest/gtest.h>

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

}  // namespace

TEST(St1Rejects, ThreeRejectsUseSequencesOneTwoThree) {
  lob::OrderBook book;
  ExpectOnlyRejected(book.add(1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 1, 1,
                     lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.add(2, lob::Side::Buy, 0, 10, lob::TimeInForce::Gtc), 2, 2,
                     lob::RejectReason::InvalidPrice);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.add(3, lob::Side::Sell, -1, 5, lob::TimeInForce::Gtc), 3, 3,
                     lob::RejectReason::InvalidPrice);
  EXPECT_TRUE(book.check_invariants());
}

TEST(St1Rejects, ZeroQuantityIsInvalidQuantityAndDoesNotAcceptTheId) {
  lob::OrderBook book;
  ExpectOnlyRejected(book.add(4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 1, 4,
                     lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.add(4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 2, 4,
                     lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());
}

TEST(St1Rejects, ZeroQuantityPrecedesThePriceCheck) {
  lob::OrderBook book;
  ExpectOnlyRejected(book.add(5, lob::Side::Buy, 0, 0, lob::TimeInForce::Gtc), 1, 5,
                     lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());
}

TEST(St1Rejects, NonPositivePriceIsInvalidPrice) {
  lob::OrderBook book;
  ExpectOnlyRejected(book.add(9, lob::Side::Buy, 0, 10, lob::TimeInForce::Gtc), 1, 9,
                     lob::RejectReason::InvalidPrice);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.add(8, lob::Side::Sell, -1, 10, lob::TimeInForce::Gtc), 2, 8,
                     lob::RejectReason::InvalidPrice);
  EXPECT_TRUE(book.check_invariants());
}

TEST(St1Rejects, RejectedIdIsNotAccepted) {
  lob::OrderBook book;
  ExpectOnlyRejected(book.add(9, lob::Side::Buy, 0, 10, lob::TimeInForce::Gtc), 1, 9,
                     lob::RejectReason::InvalidPrice);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.add(9, lob::Side::Buy, 0, 10, lob::TimeInForce::Gtc), 2, 9,
                     lob::RejectReason::InvalidPrice);
  EXPECT_TRUE(book.check_invariants());
}
