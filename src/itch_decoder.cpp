#include "lob/itch_decoder.hpp"

#include <fstream>
#include <iterator>
#include <utility>

namespace lob {
namespace {

std::uint32_t ReadU32(const std::uint8_t* bytes) {
  return (static_cast<std::uint32_t>(bytes[0]) << 24) | (static_cast<std::uint32_t>(bytes[1]) << 16) |
         (static_cast<std::uint32_t>(bytes[2]) << 8) | static_cast<std::uint32_t>(bytes[3]);
}

std::uint64_t ReadU64(const std::uint8_t* bytes) {
  return (static_cast<std::uint64_t>(ReadU32(bytes)) << 32) | ReadU32(bytes + 4);
}

std::size_t MessageLength(std::uint8_t type) {
  switch (type) {
    case 'S':
      return 12;
    case 'R':
      return 39;
    case 'H':
      return 25;
    case 'Y':
      return 20;
    case 'L':
      return 26;
    case 'V':
      return 35;
    case 'W':
      return 12;
    case 'K':
      return 28;
    case 'J':
      return 35;
    case 'h':
      return 21;
    case 'A':
      return 36;
    case 'F':
      return 40;
    case 'E':
      return 31;
    case 'C':
      return 36;
    case 'X':
      return 23;
    case 'D':
      return 19;
    case 'U':
      return 35;
    case 'P':
      return 44;
    case 'Q':
      return 40;
    case 'B':
      return 19;
    case 'I':
      return 50;
    case 'N':
      return 20;
    default:
      return 0;
  }
}

bool NamedType(std::uint8_t type) {
  return type == 'A' || type == 'F' || type == 'E' || type == 'C' || type == 'X' || type == 'D' ||
         type == 'U';
}

std::string TrimTrailingSpaces(std::string text) {
  while (!text.empty() && text.back() == ' ') {
    text.pop_back();
  }
  return text;
}

bool StockMatches(const std::string& symbol, const std::uint8_t* stock) {
  std::string field(reinterpret_cast<const char*>(stock), 8);
  return TrimTrailingSpaces(symbol) == TrimTrailingSpaces(std::move(field));
}

DecodeResult Skipped() {
  DecodeResult result;
  result.status = DecodeStatus::Skipped;
  return result;
}

DecodeResult Failed(DecodeReason reason) {
  DecodeResult result;
  result.status = DecodeStatus::Failed;
  result.reason = reason;
  return result;
}

DecodeResult Applied(CommandResult command) {
  DecodeResult result;
  result.status = DecodeStatus::Applied;
  result.command = std::move(command);
  return result;
}

CommandResult ReduceOrCancel(PooledOrderBook& book, OrderId id, Quantity removed) {
  const std::optional<PooledOrderBook::OrderDetail> found = book.find_order(id);
  if (!found.has_value() || removed >= found->remaining) {
    return book.cancel(id);
  }
  return book.modify(id, found->price, found->remaining - removed);
}

DecodeResult ApplyNamed(PooledOrderBook& book, const std::string& symbol, const std::uint8_t* message) {
  const std::uint8_t type = message[0];
  if (type == 'A' || type == 'F') {
    if (!StockMatches(symbol, message + 24)) {
      return Skipped();
    }
    const std::uint8_t side_byte = message[19];
    if (side_byte != 'B' && side_byte != 'S') {
      return Failed(DecodeReason::InvalidSide);
    }
    const Side side = side_byte == 'B' ? Side::Buy : Side::Sell;
    const OrderId id = ReadU64(message + 11);
    const Quantity shares = ReadU32(message + 20);
    const Price price = static_cast<Price>(ReadU32(message + 32));
    return Applied(book.add(id, side, price, shares, TimeInForce::Gtc));
  }
  if (type == 'D') {
    return Applied(book.cancel(ReadU64(message + 11)));
  }
  if (type == 'X') {
    return Applied(ReduceOrCancel(book, ReadU64(message + 11), ReadU32(message + 19)));
  }
  if (type == 'E' || type == 'C') {
    return Applied(ReduceOrCancel(book, ReadU64(message + 11), ReadU32(message + 19)));
  }
  const OrderId original = ReadU64(message + 11);
  const Quantity shares = ReadU32(message + 27);
  const Price price = static_cast<Price>(ReadU32(message + 31));
  return Applied(book.modify(original, price, shares));
}

}  // namespace

ItchDecoder::ItchDecoder(PooledOrderBook& book, std::string symbol)
    : book_(book), symbol_(std::move(symbol)) {}

std::vector<DecodeResult> ItchDecoder::decode_buffer(const std::vector<std::uint8_t>& bytes) {
  std::vector<DecodeResult> results;
  std::size_t offset = 0;
  while (offset < bytes.size()) {
    const std::uint8_t type = bytes[offset];
    const std::size_t length = MessageLength(type);
    if (length == 0) {
      results.push_back(Failed(DecodeReason::UnknownType));
      break;
    }
    if (bytes.size() - offset < length) {
      results.push_back(Failed(DecodeReason::Truncated));
      break;
    }
    if (!NamedType(type)) {
      results.push_back(Skipped());
    } else {
      results.push_back(ApplyNamed(book_, symbol_, bytes.data() + offset));
    }
    offset += length;
  }
  return results;
}

std::vector<DecodeResult> ItchDecoder::decode_file(const std::string& path) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    return {Failed(DecodeReason::IoError)};
  }
  const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)),
                                       std::istreambuf_iterator<char>());
  if (!input && !input.eof()) {
    return {Failed(DecodeReason::IoError)};
  }
  return decode_buffer(bytes);
}

}  // namespace lob
