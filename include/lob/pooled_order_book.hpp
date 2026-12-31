#pragma once

#include "lob/event.hpp"

#include <cstdint>
#include <optional>
#include <vector>

namespace lob {

class PooledOrderBook {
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

  enum class LadderKind : std::uint8_t { Direct, Ring };
  enum class AuctionKind : std::uint8_t { Opening, Closing };

  static std::optional<PooledOrderBook> create(std::uint64_t max_resting,
                                               std::uint64_t max_accepted, Price min_price,
                                               Price max_price, LadderKind ladder_kind);

  PooledOrderBook(const PooledOrderBook&) = delete;
  PooledOrderBook& operator=(const PooledOrderBook&) = delete;
  PooledOrderBook(PooledOrderBook&&) = default;
  PooledOrderBook& operator=(PooledOrderBook&&) = default;

  CommandResult add(OrderId id, Side side, Price price, Quantity qty, TimeInForce tif);
  CommandResult add(OrderId id, Side side, Price price, Quantity qty, TimeInForce tif,
                    std::uint64_t participant_id);
  CommandResult add_iceberg(OrderId id, Side side, Price price, Quantity display_qty,
                            Quantity total_qty, TimeInForce tif);
  CommandResult add_iceberg(OrderId id, Side side, Price price, Quantity display_qty,
                            Quantity total_qty, TimeInForce tif, std::uint64_t participant_id);
  CommandResult add_stop(OrderId id, Side side, Price stop_price, Quantity qty);
  CommandResult add_stop(OrderId id, Side side, Price stop_price, Quantity qty,
                         std::uint64_t participant_id);
  CommandResult add_stop_limit(OrderId id, Side side, Price stop_price, Price limit_price,
                               Quantity qty, TimeInForce tif);
  CommandResult add_stop_limit(OrderId id, Side side, Price stop_price, Price limit_price,
                               Quantity qty, TimeInForce tif, std::uint64_t participant_id);
  CommandResult cancel(OrderId id);
  CommandResult modify(OrderId id, Price new_price, Quantity new_qty);
  CommandResult start_auction(AuctionKind kind, Price reference_price);
  CommandResult uncross();
  CommandResult set_risk_limits(Quantity max_quantity, std::uint64_t max_notional,
                                std::uint64_t price_collar);

  std::optional<Quote> best_bid() const;
  std::optional<Quote> best_ask() const;
  std::optional<Price> spread() const;
  std::uint64_t total_resting_orders() const;
  std::uint64_t bid_level_count() const;
  std::uint64_t ask_level_count() const;
  std::vector<Quote> depth(Side side, std::uint64_t max_levels) const;
  std::optional<OrderDetail> find_order(OrderId id) const;
  LevelView level_at(Side side, Price price) const;

 private:
  static constexpr std::uint32_t kEmptyLink = 4294967295u;

  struct Order {
    OrderId id{};
    Side side{};
    Price price{};
    Quantity original{};
    Quantity remaining{};
    Quantity filled{};
    Quantity cancelled{};
    Quantity hidden{};
    Quantity peak_display{};
    bool iceberg{false};
    bool has_participant{false};
    std::uint64_t participant_id{0};
  };

  struct RestingSlot {
    bool occupied{false};
    Order order{};
    std::uint32_t prev{kEmptyLink};
    std::uint32_t next{kEmptyLink};
  };

  struct IdSlot {
    bool occupied{false};
    OrderId id{};
    bool resting{false};
    std::uint32_t resting_slot{kEmptyLink};
  };

  struct Level {
    std::uint32_t head{kEmptyLink};
    std::uint32_t tail{kEmptyLink};
    Quantity total{};
    std::uint64_t count{};
  };

  struct OccupancyBitset {
    std::vector<std::uint64_t> level0;
    std::vector<std::uint64_t> level1;
  };

  PooledOrderBook(std::uint64_t max_resting, std::uint64_t max_accepted, Price min_price,
                  Price max_price, LadderKind ladder_kind, std::size_t width);

  std::optional<std::size_t> find_id_index(OrderId id) const;
  bool id_accepted(OrderId id) const;
  bool has_free_accepted() const;
  bool has_free_resting() const;
  std::optional<std::uint32_t> find_resting_slot(OrderId id) const;
  void accept_id(OrderId id);
  void erase_id(OrderId id);
  void mark_resting(OrderId id, std::uint32_t slot);
  void clear_resting(OrderId id);
  std::uint32_t take_resting_slot();
  void free_resting_slot(std::uint32_t slot);
  bool price_in_window(Price price) const;
  std::size_t price_index(Price price) const;
  Price price_at(std::size_t index) const;
  OccupancyBitset& occupancy_for(Side side);
  const OccupancyBitset& occupancy_for(Side side) const;
  std::vector<Level>& ladder_for(Side side);
  const std::vector<Level>& ladder_for(Side side) const;
  void set_level_occupied(Side side, std::size_t index);
  void clear_level_occupied(Side side, std::size_t index);
  std::optional<std::size_t> best_index(Side side) const;
  std::optional<std::size_t> next_worse_index(Side side, std::size_t index) const;
  std::uint64_t occupied_level_count(Side side) const;
  Quantity crossing_quantity(Side side, Price price) const;
  Quantity fillable_quantity(Side side, Price price, bool has_participant,
                             std::uint64_t participant_id) const;
  bool same_participant(const Order& taker, const Order& maker) const;
  void cancel_maker_self_trade(std::uint32_t maker_slot, std::vector<Event>& events);
  CommandResult add_order(OrderId id, Side side, Price price, Quantity qty, TimeInForce tif,
                          bool has_participant, std::uint64_t participant_id);
  CommandResult add_iceberg_order(OrderId id, Side side, Price price, Quantity display_qty,
                                  Quantity total_qty, TimeInForce tif, bool has_participant,
                                  std::uint64_t participant_id);
  CommandResult add_stop_limit_order(OrderId id, Side side, Price stop_price, Price limit_price,
                                     Quantity qty, TimeInForce tif, bool has_participant,
                                     std::uint64_t participant_id);
  void match(Order& taker, std::vector<Event>& events);
  void match_any(Order& taker, std::vector<Event>& events);
  void rest(const Order& order);
  void link_tail(std::uint32_t slot);
  void unlink(std::uint32_t slot);
  void release_armed_stops(std::vector<Event>& events);
  void enter_triggered_stop(std::size_t index, std::vector<Event>& events);
  Quantity auction_quantity(const Order& order) const;
  void collect_auction_slots(Side side, std::vector<std::uint32_t>& slots) const;
  void apply_auction_leftover(std::uint32_t slot, Quantity leftover);
  std::optional<RejectReason> risk_reject(Price price, Quantity qty) const;
  void note_trade(Price price);

  struct ArmedStop {
    OrderId id{};
    Side side{};
    Price stop_price{};
    Price limit_price{};
    Quantity qty{};
    TimeInForce tif{TimeInForce::Gtc};
    bool stop_limit{false};
    std::uint64_t arrival{};
    bool has_participant{false};
    std::uint64_t participant_id{0};
  };

  std::uint64_t max_resting_{0};
  std::uint64_t max_accepted_{0};
  Price min_price_{0};
  Price max_price_{0};
  LadderKind ladder_kind_{LadderKind::Direct};
  std::uint64_t next_sequence_{1};
  std::vector<RestingSlot> resting_slots_;
  std::vector<IdSlot> id_table_;
  std::uint64_t accepted_count_{0};
  std::vector<Level> bid_ladder_;
  std::vector<Level> ask_ladder_;
  OccupancyBitset bid_occupancy_;
  OccupancyBitset ask_occupancy_;
  std::vector<ArmedStop> armed_stops_;
  std::uint64_t next_arrival_{1};
  bool auction_open_{false};
  AuctionKind auction_kind_{AuctionKind::Opening};
  Price auction_reference_{0};
  Quantity max_quantity_{0};
  std::uint64_t max_notional_{0};
  std::uint64_t price_collar_{0};
  bool has_last_trade_{false};
  Price last_trade_price_{0};
};

}  // namespace lob
