#pragma once

#include "lob/types.hpp"

#include <cstdint>
#include <variant>
#include <vector>

namespace lob {

struct Accepted {
  OrderId order_id{};
  Side side{};
  Price price{};
  Quantity qty{};
  TimeInForce time_in_force{};
};

struct Rejected {
  OrderId order_id{};
  RejectReason reason{};
};

struct Trade {
  OrderId maker_id{};
  OrderId taker_id{};
  Side taker_side{};
  Price price{};
  Quantity qty{};
  Quantity maker_remaining{};
  Quantity taker_remaining{};
};

struct Cancelled {
  OrderId order_id{};
  Quantity cancelled_qty{};
};

struct Modified {
  OrderId order_id{};
  Price old_price{};
  Price new_price{};
  Quantity old_qty{};
  Quantity new_qty{};
  bool priority_preserved{};
};

using Event = std::variant<Accepted, Rejected, Trade, Cancelled, Modified>;

struct CommandResult {
  std::uint64_t sequence{};
  std::vector<Event> events;
};

}  // namespace lob
