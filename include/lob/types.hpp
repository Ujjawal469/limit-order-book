#pragma once

#include <cstdint>

namespace lob {

using OrderId = std::uint64_t;
using Price = std::int64_t;
using Quantity = std::uint64_t;

enum class Side : std::uint8_t { Buy, Sell };

enum class TimeInForce : std::uint8_t { Gtc, Ioc, Fok, PostOnly };

enum class RejectReason : std::uint8_t {
  InvalidQuantity,
  InvalidPrice,
  DuplicateOrderId,
  FokInsufficientLiquidity,
  PostOnlyWouldCross,
  UnknownOrderId,
  InvalidTimeInForce,
  CapacityExhausted,
  PriceOutsideWindow,
  AuctionAlreadyOpen,
  NoAuctionOpen,
  UnknownInstrument,
  MaxQuantityExceeded,
  MaxNotionalExceeded,
  PriceOutsideCollar,
};

}  // namespace lob
