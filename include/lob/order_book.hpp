#pragma once

#include "lob/event.hpp"

#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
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

  struct Quote {
    Price price{};
    Quantity total{};
    std::uint64_t count{};
  };

  struct OrderDetail {
    Side side{};
    Price price{};
    Quantity initial{};
    Quantity remaining{};
    Quantity filled{};
  };

  OrderBook() = default;
  OrderBook(const OrderBook&) = delete;
  OrderBook& operator=(const OrderBook&) = delete;
  OrderBook(OrderBook&&) = default;
  OrderBook& operator=(OrderBook&&) = default;

  CommandResult add(OrderId id, Side side, Price price, Quantity qty, TimeInForce tif);
  CommandResult cancel(OrderId id);
  CommandResult modify(OrderId id, Price new_price, Quantity new_qty);

  std::optional<Quote> best_bid() const;
  std::optional<Quote> best_ask() const;
  std::optional<Price> spread() const;
  std::uint64_t total_resting_orders() const;
  std::uint64_t bid_level_count() const;
  std::uint64_t ask_level_count() const;
  std::vector<Quote> depth(Side side, std::uint64_t max_levels) const;
  std::optional<OrderDetail> find_order(OrderId id) const;
  LevelView level_at(Side side, Price price) const;
  bool check_invariants() const;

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

  struct Accounting {
    Quantity initial{};
    Quantity remaining{};
    Quantity filled{};
    Quantity cancelled{};
  };

  void match(Order& taker, std::vector<Event>& events);
  void rest(const Order& order);
  void write_ledger(const Order& order);

  std::uint64_t next_sequence_{1};
  std::unordered_map<OrderId, Accounting> accepted_;
  std::map<Price, Level, std::greater<Price>> bids_;
  std::map<Price, Level, std::less<Price>> asks_;
  std::unordered_map<OrderId, RestingLocation> resting_index_;
};

}  // namespace lob
