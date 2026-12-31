#pragma once

#include "lob/pooled_order_book.hpp"

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace lob {

class InstrumentRouter {
 public:
  static std::optional<InstrumentRouter> create(const std::vector<std::uint64_t>& instrument_ids,
                                                std::uint64_t max_resting,
                                                std::uint64_t max_accepted, Price min_price,
                                                Price max_price,
                                                PooledOrderBook::LadderKind ladder_kind);

  InstrumentRouter(const InstrumentRouter&) = delete;
  InstrumentRouter& operator=(const InstrumentRouter&) = delete;
  InstrumentRouter(InstrumentRouter&&) = default;
  InstrumentRouter& operator=(InstrumentRouter&&) = default;

  CommandResult add(std::uint64_t instrument_id, OrderId id, Side side, Price price, Quantity qty,
                    TimeInForce tif);
  CommandResult add(std::uint64_t instrument_id, OrderId id, Side side, Price price, Quantity qty,
                    TimeInForce tif, std::uint64_t participant_id);
  CommandResult add_iceberg(std::uint64_t instrument_id, OrderId id, Side side, Price price,
                            Quantity display_qty, Quantity total_qty, TimeInForce tif);
  CommandResult add_iceberg(std::uint64_t instrument_id, OrderId id, Side side, Price price,
                            Quantity display_qty, Quantity total_qty, TimeInForce tif,
                            std::uint64_t participant_id);
  CommandResult add_stop(std::uint64_t instrument_id, OrderId id, Side side, Price stop_price,
                         Quantity qty);
  CommandResult add_stop(std::uint64_t instrument_id, OrderId id, Side side, Price stop_price,
                         Quantity qty, std::uint64_t participant_id);
  CommandResult add_stop_limit(std::uint64_t instrument_id, OrderId id, Side side, Price stop_price,
                               Price limit_price, Quantity qty, TimeInForce tif);
  CommandResult add_stop_limit(std::uint64_t instrument_id, OrderId id, Side side, Price stop_price,
                               Price limit_price, Quantity qty, TimeInForce tif,
                               std::uint64_t participant_id);
  CommandResult cancel(std::uint64_t instrument_id, OrderId id);
  CommandResult modify(std::uint64_t instrument_id, OrderId id, Price new_price, Quantity new_qty);
  CommandResult start_auction(std::uint64_t instrument_id, PooledOrderBook::AuctionKind kind,
                              Price reference_price);
  CommandResult uncross(std::uint64_t instrument_id);
  CommandResult set_risk_limits(std::uint64_t instrument_id, Quantity max_quantity,
                                std::uint64_t max_notional, std::uint64_t price_collar);

  std::optional<PooledOrderBook::Quote> best_bid(std::uint64_t instrument_id) const;
  std::optional<PooledOrderBook::Quote> best_ask(std::uint64_t instrument_id) const;
  std::optional<Price> spread(std::uint64_t instrument_id) const;
  std::uint64_t total_resting_orders(std::uint64_t instrument_id) const;
  std::uint64_t bid_level_count(std::uint64_t instrument_id) const;
  std::uint64_t ask_level_count(std::uint64_t instrument_id) const;
  std::vector<PooledOrderBook::Quote> depth(std::uint64_t instrument_id, Side side,
                                            std::uint64_t max_levels) const;
  std::optional<PooledOrderBook::OrderDetail> find_order(std::uint64_t instrument_id,
                                                        OrderId id) const;
  PooledOrderBook::LevelView level_at(std::uint64_t instrument_id, Side side, Price price) const;

 private:
  InstrumentRouter() = default;

  PooledOrderBook* find_book(std::uint64_t instrument_id);
  const PooledOrderBook* find_book(std::uint64_t instrument_id) const;
  static CommandResult unknown_instrument();

  std::vector<std::pair<std::uint64_t, PooledOrderBook>> books_;
};

}  // namespace lob
