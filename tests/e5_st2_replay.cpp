#include "lob/itch_replay.hpp"

#include <gtest/gtest.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <variant>
#include <vector>

#ifndef LOB_REPLAY_BIN
#define LOB_REPLAY_BIN "./replay"
#endif

namespace {

std::string RunReplay(const std::string& args) {
  const std::string command = std::string("\"") + LOB_REPLAY_BIN + "\" " + args + " > /tmp/e5_replay_out.txt";
  const int status = std::system(command.c_str());
  std::ifstream input("/tmp/e5_replay_out.txt");
  std::string text((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
  text += "status=" + std::to_string(status) + "\n";
  return text;
}

std::size_t MessageLength(std::uint8_t type) {
  if (type == 'A') return 36;
  if (type == 'F') return 40;
  if (type == 'E') return 31;
  if (type == 'C') return 36;
  if (type == 'X') return 23;
  if (type == 'D') return 19;
  if (type == 'U') return 35;
  return 0;
}

bool HasType(const std::vector<std::uint8_t>& bytes, char type) {
  std::size_t offset = 0;
  while (offset < bytes.size()) {
    if (bytes[offset] == static_cast<std::uint8_t>(type)) {
      return true;
    }
    const std::size_t length = MessageLength(bytes[offset]);
    if (length == 0 || bytes.size() - offset < length) {
      return false;
    }
    offset += length;
  }
  return false;
}

}  // namespace

TEST(E5St2Replay, SyntheticSeedIsStableAndNamed) {
  const std::vector<std::uint8_t> first = lob::MakeSyntheticStream(1, "S");
  const std::vector<std::uint8_t> second = lob::MakeSyntheticStream(1, "S");
  EXPECT_EQ(first, second);
  EXPECT_EQ(lob::CountMessages(first), 32u);
  EXPECT_TRUE(HasType(first, 'A') || HasType(first, 'F'));
  EXPECT_TRUE(HasType(first, 'E') || HasType(first, 'C'));
  EXPECT_TRUE(HasType(first, 'X'));
  EXPECT_TRUE(HasType(first, 'D'));
  EXPECT_TRUE(HasType(first, 'U'));
}

TEST(E5St2Replay, SyntheticReplayAppliesGtcAddAndQueries) {
  std::optional<lob::PooledOrderBook> book = lob::MakeReplayBook();
  ASSERT_TRUE(book.has_value());
  const lob::ReplayReport report = lob::ReplaySynthetic(*book, "S", 1);
  ASSERT_FALSE(report.results.empty());
  EXPECT_EQ(report.results.front().status, lob::DecodeStatus::Applied);
  ASSERT_TRUE(report.results.front().command.has_value());
  ASSERT_FALSE(report.results.front().command->events.empty());
  const auto* accepted = std::get_if<lob::Accepted>(&report.results.front().command->events.front());
  ASSERT_NE(accepted, nullptr);
  EXPECT_EQ(accepted->time_in_force, lob::TimeInForce::Gtc);
  EXPECT_EQ(accepted->order_id, 1u);

  std::optional<lob::PooledOrderBook> fresh = lob::MakeReplayBook();
  ASSERT_TRUE(fresh.has_value());
  lob::ItchDecoder decoder(*fresh, "S");
  decoder.decode_buffer(lob::MakeSyntheticStream(1, "S"));
  EXPECT_EQ(report.best_bid.has_value(), fresh->best_bid().has_value());
  if (report.best_bid.has_value() && fresh->best_bid().has_value()) {
    EXPECT_EQ(report.best_bid->price, fresh->best_bid()->price);
    EXPECT_EQ(report.best_bid->total, fresh->best_bid()->total);
  }
  EXPECT_EQ(report.best_ask.has_value(), fresh->best_ask().has_value());
  if (report.best_ask.has_value() && fresh->best_ask().has_value()) {
    EXPECT_EQ(report.best_ask->price, fresh->best_ask()->price);
    EXPECT_EQ(report.best_ask->total, fresh->best_ask()->total);
  }
  ASSERT_FALSE(report.orders.empty());
  const auto found = fresh->find_order(report.orders.front().first);
  EXPECT_EQ(report.orders.front().second.has_value(), found.has_value());
}

TEST(E5St2Replay, FileReplayAndMissingFile) {
  const std::vector<std::uint8_t> bytes = lob::MakeSyntheticStream(1, "S");
  {
    std::ofstream output("/tmp/e5_replay_seed1.itch", std::ios::binary);
    output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  }
  std::optional<lob::PooledOrderBook> book = lob::MakeReplayBook();
  ASSERT_TRUE(book.has_value());
  const lob::ReplayReport file_report = lob::ReplayFile(*book, "S", "/tmp/e5_replay_seed1.itch");
  EXPECT_FALSE(file_report.io_error);
  EXPECT_EQ(file_report.results.size(), 32u);

  std::optional<lob::PooledOrderBook> empty = lob::MakeReplayBook();
  ASSERT_TRUE(empty.has_value());
  const lob::ReplayReport missing = lob::ReplayFile(*empty, "S", "/tmp/e5_replay_missing_file.itch");
  ASSERT_EQ(missing.results.size(), 1u);
  EXPECT_EQ(missing.results.front().status, lob::DecodeStatus::Failed);
  ASSERT_TRUE(missing.results.front().reason.has_value());
  EXPECT_EQ(*missing.results.front().reason, lob::DecodeReason::IoError);
  EXPECT_EQ(empty->total_resting_orders(), 0u);
  const lob::CommandResult next = empty->add(1, lob::Side::Buy, 100, 1, lob::TimeInForce::Gtc);
  EXPECT_EQ(next.sequence, 1u);
}

TEST(E5St2Replay, TruncatedAndOtherSymbol) {
  std::vector<std::uint8_t> truncated = lob::MakeSyntheticStream(1, "S");
  truncated.push_back(static_cast<std::uint8_t>('A'));
  truncated.push_back(0);
  std::optional<lob::PooledOrderBook> book = lob::MakeReplayBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  const std::vector<lob::DecodeResult> results = decoder.decode_buffer(truncated);
  ASSERT_FALSE(results.empty());
  EXPECT_EQ(results.back().status, lob::DecodeStatus::Failed);
  ASSERT_TRUE(results.back().reason.has_value());
  EXPECT_EQ(*results.back().reason, lob::DecodeReason::Truncated);

  std::vector<std::uint8_t> other;
  const std::vector<std::uint8_t> foreign = lob::MakeSyntheticStream(1, "T");
  other.insert(other.end(), foreign.begin(), foreign.begin() + 36);
  std::optional<lob::PooledOrderBook> skipped_book = lob::MakeReplayBook();
  ASSERT_TRUE(skipped_book.has_value());
  lob::ItchDecoder skipped(*skipped_book, "S");
  const std::vector<lob::DecodeResult> skip_results = skipped.decode_buffer(other);
  ASSERT_EQ(skip_results.size(), 1u);
  EXPECT_EQ(skip_results.front().status, lob::DecodeStatus::Skipped);
  EXPECT_EQ(skipped_book->total_resting_orders(), 0u);
}

TEST(E5St2Replay, CommandLineFlags) {
  const std::string synthetic = RunReplay("--synthetic 1");
  EXPECT_NE(synthetic.find("best_bid="), std::string::npos);
  EXPECT_NE(synthetic.find("find_order"), std::string::npos);
  EXPECT_NE(synthetic.find("status=0"), std::string::npos);

  const std::string missing = RunReplay("--file /tmp/e5_replay_missing_file.itch");
  EXPECT_NE(missing.find("IoError"), std::string::npos);

  const std::vector<std::uint8_t> bytes = lob::MakeSyntheticStream(1, "S");
  {
    std::ofstream output("/tmp/e5_replay_cli.itch", std::ios::binary);
    output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  }
  const std::string file = RunReplay("--file /tmp/e5_replay_cli.itch");
  EXPECT_NE(file.find("best_bid="), std::string::npos);
  EXPECT_NE(file.find("status=0"), std::string::npos);
}
