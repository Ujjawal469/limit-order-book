#include "lob/itch_decoder.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <fstream>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace {

void AppendU32(std::vector<std::uint8_t>& bytes, std::uint32_t value) {
  bytes.push_back(static_cast<std::uint8_t>((value >> 24) & 0xff));
  bytes.push_back(static_cast<std::uint8_t>((value >> 16) & 0xff));
  bytes.push_back(static_cast<std::uint8_t>((value >> 8) & 0xff));
  bytes.push_back(static_cast<std::uint8_t>(value & 0xff));
}

void AppendU64(std::vector<std::uint8_t>& bytes, std::uint64_t value) {
  AppendU32(bytes, static_cast<std::uint32_t>(value >> 32));
  AppendU32(bytes, static_cast<std::uint32_t>(value & 0xffffffffu));
}

std::vector<std::uint8_t> MakeAc3Add() {
  std::vector<std::uint8_t> bytes;
  bytes.push_back('A');
  bytes.insert(bytes.end(), 10, 0);
  AppendU64(bytes, 1);
  bytes.push_back('B');
  AppendU32(bytes, 10);
  bytes.push_back('S');
  bytes.insert(bytes.end(), 7, ' ');
  AppendU32(bytes, 100);
  return bytes;
}

}  // namespace

TEST(E3St3File, Ac16FileInputMatchesBufferInput) {
  const std::vector<std::uint8_t> bytes = MakeAc3Add();
  const std::string path = "e3_st3_ac3.bin";
  {
    std::ofstream output(path, std::ios::binary);
    ASSERT_TRUE(output.good());
    output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  }

  std::optional<lob::PooledOrderBook> file_book =
      lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  std::optional<lob::PooledOrderBook> buffer_book =
      lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(file_book.has_value());
  ASSERT_TRUE(buffer_book.has_value());

  lob::ItchDecoder file_decoder(*file_book, "S");
  lob::ItchDecoder buffer_decoder(*buffer_book, "S");
  const std::vector<lob::DecodeResult> file_results = file_decoder.decode_file(path);
  const std::vector<lob::DecodeResult> buffer_results = buffer_decoder.decode_buffer(bytes);

  ASSERT_EQ(file_results.size(), 1u);
  ASSERT_EQ(buffer_results.size(), 1u);
  EXPECT_EQ(file_results[0].status, buffer_results[0].status);
  EXPECT_EQ(file_results[0].status, lob::DecodeStatus::Applied);
  ASSERT_TRUE(file_results[0].command.has_value());
  ASSERT_TRUE(buffer_results[0].command.has_value());
  EXPECT_EQ(file_results[0].command->sequence, buffer_results[0].command->sequence);
  EXPECT_EQ(file_results[0].command->sequence, 1u);
  ASSERT_EQ(file_results[0].command->events.size(), 1u);
  ASSERT_EQ(buffer_results[0].command->events.size(), 1u);
  const auto* file_accepted = std::get_if<lob::Accepted>(&file_results[0].command->events.front());
  const auto* buffer_accepted = std::get_if<lob::Accepted>(&buffer_results[0].command->events.front());
  ASSERT_NE(file_accepted, nullptr);
  ASSERT_NE(buffer_accepted, nullptr);
  EXPECT_EQ(file_accepted->order_id, buffer_accepted->order_id);
  EXPECT_EQ(file_accepted->price, buffer_accepted->price);
  EXPECT_EQ(file_accepted->qty, buffer_accepted->qty);
  EXPECT_EQ(file_book->find_order(1)->remaining, buffer_book->find_order(1)->remaining);
}
