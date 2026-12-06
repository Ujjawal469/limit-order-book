#pragma once

#include "lob/event.hpp"

#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace lob {

class OrderBook {
 public:
  struct OrderView {
    OrderId id{};
    Quantity original{};
    Quantity remaining{};
    Quantity filled{};
    Quantity cancelled{};
  };

  struct LevelView {
    std::vector<OrderView> orders;
    Quantity total{};
    std::uint64_t count{};
  };

  OrderBook() = default;
  OrderBook(const OrderBook&) = delete;
  OrderBook& operator=(const OrderBook&) = delete;
  OrderBook(OrderBook&&) = default;
  OrderBook& operator=(OrderBook&&) = default;

  CommandResult add(OrderId id, Side side, Price price, Quantity qty, TimeInForce tif);

  std::optional<Price> best_bid() const;
  std::optional<Price> best_ask() const;
  LevelView level_at(Side side, Price price) const;

 private:
  struct Order {
    OrderId id{};
    Side side{};
    Price price{};
    Quantity original{};
    Quantity remaining{};
    Quantity filled{};
    Quantity cancelled{};
  };

  struct Level {
    std::list<Order> orders;
    Quantity total{};
    std::uint64_t count{};
  };

  struct RestingLocation {
    Side side{};
    Price price{};
    std::list<Order>::iterator order{};
  };

  void match(Order& taker, std::vector<Event>& events);
  void rest(const Order& order);

  std::uint64_t next_sequence_{1};
  std::unordered_set<OrderId> accepted_ids_;
  std::map<Price, Level, std::greater<Price>> bids_;
  std::map<Price, Level, std::less<Price>> asks_;
  std::unordered_map<OrderId, RestingLocation> resting_index_;
};

}  // namespace lob
