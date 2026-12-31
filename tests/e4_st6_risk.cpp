#include "lob/instrument_router.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <variant>
#include <vector>

namespace {

lob::PooledOrderBook MakeBook() {
  std::optional<lob::PooledOrderBook> book =
      lob::PooledOrderBook::create(8, 8, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  EXPECT_TRUE(book.has_value());
  return std::move(*book);
}

void ExpectRejected(const lob::CommandResult& result, lob::RejectReason reason) {
  ASSERT_EQ(result.events.size(), 1u);
  const auto* rejected = std::get_if<lob::Rejected>(&result.events.front());
  ASSERT_NE(rejected, nullptr);
  EXPECT_EQ(rejected->reason, reason);
}

bool HasTrade(const lob::CommandResult& result) {
  for (const lob::Event& event : result.events) {
    if (std::get_if<lob::Trade>(&event) != nullptr) {
      return true;
    }
  }
  return false;
}

bool HasRejected(const lob::CommandResult& result, lob::RejectReason reason) {
  for (const lob::Event& event : result.events) {
    const auto* rejected = std::get_if<lob::Rejected>(&event);
    if (rejected != nullptr && rejected->reason == reason) {
      return true;
    }
  }
  return false;
}

}  // namespace

TEST(E4St6Risk, Ac67SetterStoresLimits) {
  lob::PooledOrderBook book = MakeBook();
  const lob::CommandResult set = book.set_risk_limits(5, 1000, 2);
  EXPECT_EQ(set.sequence, 1u);
  for (const lob::Event& event : set.events) {
    EXPECT_EQ(std::get_if<lob::Rejected>(&event), nullptr);
  }
  const lob::CommandResult buy = book.add(1, lob::Side::Buy, 100, 5, lob::TimeInForce::Gtc);
  EXPECT_NE(std::get_if<lob::Accepted>(&buy.events.front()), nullptr);
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 5u);
}

TEST(E4St6Risk, Ac68ZeroDisablesChecks) {
  lob::PooledOrderBook book = MakeBook();
  const lob::CommandResult first = book.add(1, lob::Side::Buy, 100, 6, lob::TimeInForce::Gtc);
  EXPECT_NE(std::get_if<lob::Accepted>(&first.events.front()), nullptr);
  book.set_risk_limits(0, 0, 0);
  const lob::CommandResult second = book.add(2, lob::Side::Buy, 100, 6, lob::TimeInForce::Gtc);
  EXPECT_NE(std::get_if<lob::Accepted>(&second.events.front()), nullptr);
  EXPECT_EQ(book.total_resting_orders(), 2u);
}

TEST(E4St6Risk, Ac69ThroughAc72AndAc81WorkedTrace) {
  lob::PooledOrderBook book = MakeBook();
  book.set_risk_limits(5, 1000, 2);

  const lob::CommandResult sell = book.add(1, lob::Side::Sell, 100, 3, lob::TimeInForce::Gtc);
  EXPECT_NE(std::get_if<lob::Accepted>(&sell.events.front()), nullptr);
  ASSERT_TRUE(book.find_order(1).has_value());

  const lob::CommandResult trade = book.add(2, lob::Side::Buy, 100, 3, lob::TimeInForce::Gtc);
  EXPECT_TRUE(HasTrade(trade));
  EXPECT_EQ(book.total_resting_orders(), 0u);

  const lob::CommandResult qty = book.add(3, lob::Side::Buy, 100, 6, lob::TimeInForce::Gtc);
  ExpectRejected(qty, lob::RejectReason::MaxQuantityExceeded);
  EXPECT_EQ(book.total_resting_orders(), 0u);

  const lob::CommandResult collar = book.add(4, lob::Side::Buy, 103, 4, lob::TimeInForce::Gtc);
  ExpectRejected(collar, lob::RejectReason::PriceOutsideCollar);
  EXPECT_EQ(book.total_resting_orders(), 0u);

  const lob::CommandResult pass = book.add(5, lob::Side::Buy, 101, 4, lob::TimeInForce::Gtc);
  EXPECT_NE(std::get_if<lob::Accepted>(&pass.events.front()), nullptr);
  ASSERT_TRUE(book.find_order(5).has_value());
  EXPECT_EQ(book.find_order(5)->remaining, 4u);
  EXPECT_EQ(book.find_order(5)->price, 101);
}

TEST(E4St6Risk, Ac70NotionalBreach) {
  lob::PooledOrderBook book = MakeBook();
  book.set_risk_limits(20, 500, 0);
  const lob::CommandResult buy = book.add(1, lob::Side::Buy, 100, 6, lob::TimeInForce::Gtc);
  ExpectRejected(buy, lob::RejectReason::MaxNotionalExceeded);
  EXPECT_EQ(book.total_resting_orders(), 0u);
}

TEST(E4St6Risk, Ac73ExistingRejectsRunFirst) {
  lob::PooledOrderBook book = MakeBook();
  book.set_risk_limits(5, 1000, 2);
  const lob::CommandResult zero = book.add(1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectRejected(zero, lob::RejectReason::InvalidQuantity);
}

TEST(E4St6Risk, Ac74ModifyRejectKeepsRestingOrder) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Buy, 100, 2, lob::TimeInForce::Gtc);
  book.set_risk_limits(5, 1000, 0);
  const lob::CommandResult modified = book.modify(1, 100, 6);
  ExpectRejected(modified, lob::RejectReason::MaxQuantityExceeded);
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 2u);
  EXPECT_EQ(book.find_order(1)->price, 100);
}

TEST(E4St6Risk, Ac75IcebergUsesTotalQuantity) {
  lob::PooledOrderBook book = MakeBook();
  book.set_risk_limits(5, 1000, 0);
  const lob::CommandResult iceberg =
      book.add_iceberg(1, lob::Side::Sell, 100, 2, 6, lob::TimeInForce::Gtc);
  ExpectRejected(iceberg, lob::RejectReason::MaxQuantityExceeded);
  EXPECT_EQ(book.total_resting_orders(), 0u);
}

TEST(E4St6Risk, Ac76TriggeredStopIsCheckedAgain) {
  lob::PooledOrderBook book = MakeBook();
  book.set_risk_limits(10, 10000, 0);
  const lob::CommandResult armed = book.add_stop(1, lob::Side::Buy, 101, 6);
  EXPECT_NE(std::get_if<lob::Accepted>(&armed.events.front()), nullptr);
  book.set_risk_limits(5, 1000, 0);
  book.add(2, lob::Side::Sell, 101, 1, lob::TimeInForce::Gtc);
  const lob::CommandResult trigger = book.add(3, lob::Side::Buy, 101, 1, lob::TimeInForce::Gtc);
  EXPECT_TRUE(HasTrade(trigger));
  EXPECT_TRUE(HasRejected(trigger, lob::RejectReason::MaxQuantityExceeded));
  EXPECT_FALSE(book.find_order(1).has_value());
}

TEST(E4St6Risk, Ac77AuctionEntryIsRiskChecked) {
  lob::PooledOrderBook book = MakeBook();
  book.start_auction(lob::PooledOrderBook::AuctionKind::Opening, 100);
  book.set_risk_limits(5, 1000, 0);
  const lob::CommandResult buy = book.add(1, lob::Side::Buy, 100, 6, lob::TimeInForce::Gtc);
  ExpectRejected(buy, lob::RejectReason::MaxQuantityExceeded);
  EXPECT_EQ(book.total_resting_orders(), 0u);
}

TEST(E4St6Risk, Ac78RouterSetterStaysOnOneInstrument) {
  std::optional<lob::InstrumentRouter> created = lob::InstrumentRouter::create(
      std::vector<std::uint64_t>{1, 2}, 8, 8, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(created.has_value());
  lob::InstrumentRouter router = std::move(*created);
  router.set_risk_limits(1, 5, 1000, 0);
  const lob::CommandResult blocked =
      router.add(1, 1, lob::Side::Buy, 100, 6, lob::TimeInForce::Gtc);
  ExpectRejected(blocked, lob::RejectReason::MaxQuantityExceeded);
  const lob::CommandResult allowed =
      router.add(2, 1, lob::Side::Buy, 100, 6, lob::TimeInForce::Gtc);
  EXPECT_NE(std::get_if<lob::Accepted>(&allowed.events.front()), nullptr);
  const lob::CommandResult unknown = router.set_risk_limits(9, 5, 1000, 0);
  EXPECT_EQ(unknown.sequence, 0u);
  ExpectRejected(unknown, lob::RejectReason::UnknownInstrument);
}
