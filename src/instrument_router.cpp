#include "lob/instrument_router.hpp"

#include <unordered_set>

namespace lob {

std::optional<InstrumentRouter> InstrumentRouter::create(
    const std::vector<std::uint64_t>& instrument_ids, std::uint64_t max_resting,
    std::uint64_t max_accepted, Price min_price, Price max_price,
    PooledOrderBook::LadderKind ladder_kind) {
  if (instrument_ids.empty()) {
    return std::nullopt;
  }
  std::unordered_set<std::uint64_t> seen;
  for (const std::uint64_t instrument_id : instrument_ids) {
    if (!seen.insert(instrument_id).second) {
      return std::nullopt;
    }
  }

  InstrumentRouter router;
  router.books_.reserve(instrument_ids.size());
  for (const std::uint64_t instrument_id : instrument_ids) {
    std::optional<PooledOrderBook> book =
        PooledOrderBook::create(max_resting, max_accepted, min_price, max_price, ladder_kind);
    if (!book.has_value()) {
      return std::nullopt;
    }
    router.books_.push_back({instrument_id, std::move(*book)});
  }
  return router;
}

PooledOrderBook* InstrumentRouter::find_book(std::uint64_t instrument_id) {
  for (auto& entry : books_) {
    if (entry.first == instrument_id) {
      return &entry.second;
    }
  }
  return nullptr;
}

const PooledOrderBook* InstrumentRouter::find_book(std::uint64_t instrument_id) const {
  for (const auto& entry : books_) {
    if (entry.first == instrument_id) {
      return &entry.second;
    }
  }
  return nullptr;
}

CommandResult InstrumentRouter::unknown_instrument() {
  return CommandResult{0, {Rejected{0, RejectReason::UnknownInstrument}}};
}

CommandResult InstrumentRouter::add(std::uint64_t instrument_id, OrderId id, Side side, Price price,
                                    Quantity qty, TimeInForce tif) {
  PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return unknown_instrument();
  }
  return book->add(id, side, price, qty, tif);
}

CommandResult InstrumentRouter::add(std::uint64_t instrument_id, OrderId id, Side side, Price price,
                                    Quantity qty, TimeInForce tif, std::uint64_t participant_id) {
  PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return unknown_instrument();
  }
  return book->add(id, side, price, qty, tif, participant_id);
}

CommandResult InstrumentRouter::add_iceberg(std::uint64_t instrument_id, OrderId id, Side side,
                                            Price price, Quantity display_qty, Quantity total_qty,
                                            TimeInForce tif) {
  PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return unknown_instrument();
  }
  return book->add_iceberg(id, side, price, display_qty, total_qty, tif);
}

CommandResult InstrumentRouter::add_iceberg(std::uint64_t instrument_id, OrderId id, Side side,
                                            Price price, Quantity display_qty, Quantity total_qty,
                                            TimeInForce tif, std::uint64_t participant_id) {
  PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return unknown_instrument();
  }
  return book->add_iceberg(id, side, price, display_qty, total_qty, tif, participant_id);
}

CommandResult InstrumentRouter::add_stop(std::uint64_t instrument_id, OrderId id, Side side,
                                         Price stop_price, Quantity qty) {
  PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return unknown_instrument();
  }
  return book->add_stop(id, side, stop_price, qty);
}

CommandResult InstrumentRouter::add_stop(std::uint64_t instrument_id, OrderId id, Side side,
                                         Price stop_price, Quantity qty,
                                         std::uint64_t participant_id) {
  PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return unknown_instrument();
  }
  return book->add_stop(id, side, stop_price, qty, participant_id);
}

CommandResult InstrumentRouter::add_stop_limit(std::uint64_t instrument_id, OrderId id, Side side,
                                               Price stop_price, Price limit_price, Quantity qty,
                                               TimeInForce tif) {
  PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return unknown_instrument();
  }
  return book->add_stop_limit(id, side, stop_price, limit_price, qty, tif);
}

CommandResult InstrumentRouter::add_stop_limit(std::uint64_t instrument_id, OrderId id, Side side,
                                               Price stop_price, Price limit_price, Quantity qty,
                                               TimeInForce tif, std::uint64_t participant_id) {
  PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return unknown_instrument();
  }
  return book->add_stop_limit(id, side, stop_price, limit_price, qty, tif, participant_id);
}

CommandResult InstrumentRouter::cancel(std::uint64_t instrument_id, OrderId id) {
  PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return unknown_instrument();
  }
  return book->cancel(id);
}

CommandResult InstrumentRouter::modify(std::uint64_t instrument_id, OrderId id, Price new_price,
                                       Quantity new_qty) {
  PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return unknown_instrument();
  }
  return book->modify(id, new_price, new_qty);
}

CommandResult InstrumentRouter::start_auction(std::uint64_t instrument_id,
                                              PooledOrderBook::AuctionKind kind,
                                              Price reference_price) {
  PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return unknown_instrument();
  }
  return book->start_auction(kind, reference_price);
}

CommandResult InstrumentRouter::uncross(std::uint64_t instrument_id) {
  PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return unknown_instrument();
  }
  return book->uncross();
}

CommandResult InstrumentRouter::set_risk_limits(std::uint64_t instrument_id, Quantity max_quantity,
                                                std::uint64_t max_notional,
                                                std::uint64_t price_collar) {
  PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return unknown_instrument();
  }
  return book->set_risk_limits(max_quantity, max_notional, price_collar);
}

std::optional<PooledOrderBook::Quote> InstrumentRouter::best_bid(std::uint64_t instrument_id) const {
  const PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return std::nullopt;
  }
  return book->best_bid();
}

std::optional<PooledOrderBook::Quote> InstrumentRouter::best_ask(std::uint64_t instrument_id) const {
  const PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return std::nullopt;
  }
  return book->best_ask();
}

std::optional<Price> InstrumentRouter::spread(std::uint64_t instrument_id) const {
  const PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return std::nullopt;
  }
  return book->spread();
}

std::uint64_t InstrumentRouter::total_resting_orders(std::uint64_t instrument_id) const {
  const PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return 0;
  }
  return book->total_resting_orders();
}

std::uint64_t InstrumentRouter::bid_level_count(std::uint64_t instrument_id) const {
  const PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return 0;
  }
  return book->bid_level_count();
}

std::uint64_t InstrumentRouter::ask_level_count(std::uint64_t instrument_id) const {
  const PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return 0;
  }
  return book->ask_level_count();
}

std::vector<PooledOrderBook::Quote> InstrumentRouter::depth(std::uint64_t instrument_id, Side side,
                                                            std::uint64_t max_levels) const {
  const PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return {};
  }
  return book->depth(side, max_levels);
}

std::optional<PooledOrderBook::OrderDetail> InstrumentRouter::find_order(std::uint64_t instrument_id,
                                                                        OrderId id) const {
  const PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return std::nullopt;
  }
  return book->find_order(id);
}

PooledOrderBook::LevelView InstrumentRouter::level_at(std::uint64_t instrument_id, Side side,
                                                      Price price) const {
  const PooledOrderBook* book = find_book(instrument_id);
  if (book == nullptr) {
    return PooledOrderBook::LevelView{};
  }
  return book->level_at(side, price);
}

}  // namespace lob
