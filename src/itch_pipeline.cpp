#include "lob/itch_pipeline.hpp"

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <pthread.h>
#include <sched.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <chrono>
#include <cstring>
#include <fstream>
#include <iterator>
#include <thread>

namespace lob {
namespace {

std::uint16_t ReadU16(const std::uint8_t* bytes) {
  return static_cast<std::uint16_t>((static_cast<std::uint16_t>(bytes[0]) << 8) | bytes[1]);
}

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

PacketResult PacketFailed(PacketReason reason, std::uint64_t sequence) {
  PacketResult result;
  result.status = PacketStatus::Failed;
  result.reason = reason;
  result.sequence = sequence;
  return result;
}

bool ResolveInterface(const std::string& iface, in_addr& address) {
  if (inet_pton(AF_INET, iface.c_str(), &address) == 1) {
    return true;
  }
  ifaddrs* list = nullptr;
  if (getifaddrs(&list) != 0) {
    return false;
  }
  bool found = false;
  for (ifaddrs* entry = list; entry != nullptr; entry = entry->ifa_next) {
    if (entry->ifa_addr == nullptr || entry->ifa_addr->sa_family != AF_INET) {
      continue;
    }
    if (iface == entry->ifa_name) {
      address = reinterpret_cast<sockaddr_in*>(entry->ifa_addr)->sin_addr;
      found = true;
      break;
    }
  }
  freeifaddrs(list);
  return found;
}

}  // namespace

ItchPipeline::ItchPipeline(PooledOrderBook& book, std::string symbol, std::size_t capacity,
                           int ingress_core, int matcher_core)
    : book_(book),
      symbol_(std::move(symbol)),
      capacity_(capacity),
      ingress_core_(ingress_core),
      matcher_core_(matcher_core),
      queue_(SpscQueue::create(capacity)) {}

ItchPipeline::~ItchPipeline() {
  stop();
  if (socket_fd_ >= 0) {
    close(socket_fd_);
  }
}

bool ItchPipeline::pin_current(int core, std::atomic<bool>& pinned_only) {
  cpu_set_t set;
  CPU_ZERO(&set);
  CPU_SET(core, &set);
  if (pthread_setaffinity_np(pthread_self(), sizeof(set), &set) != 0) {
    pinned_only.store(false, std::memory_order_release);
    return false;
  }
  cpu_set_t observed;
  CPU_ZERO(&observed);
  if (pthread_getaffinity_np(pthread_self(), sizeof(observed), &observed) != 0) {
    pinned_only.store(false, std::memory_order_release);
    return false;
  }
  bool only = CPU_ISSET(core, &observed);
  for (int cpu = 0; cpu < CPU_SETSIZE; ++cpu) {
    if (cpu != core && CPU_ISSET(cpu, &observed)) {
      only = false;
    }
  }
  pinned_only.store(only, std::memory_order_release);
  return only;
}

bool ItchPipeline::start_threads() {
  if (!queue_.has_value() || ingress_.joinable() || matcher_.joinable()) {
    return false;
  }
  stop_.store(false, std::memory_order_release);
  ingress_done_.store(false, std::memory_order_release);
  ingress_pinned_.store(false, std::memory_order_release);
  matcher_pinned_.store(false, std::memory_order_release);
  pin_failed_.store(false, std::memory_order_release);
  joined_.store(false, std::memory_order_release);
  {
    std::lock_guard<std::mutex> lock(results_mutex_);
    results_.clear();
  }
  expected_.reset();
  matcher_ = std::thread([this] { matcher_main(); });
  ingress_ = std::thread([this] { ingress_main(); });
  for (int i = 0; i < 200; ++i) {
    if (pin_failed_.load(std::memory_order_acquire)) {
      stop();
      return false;
    }
    if (ingress_pinned_.load(std::memory_order_acquire) &&
        matcher_pinned_.load(std::memory_order_acquire)) {
      return true;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  stop();
  return false;
}

bool ItchPipeline::start_buffer(const std::vector<std::uint8_t>& bytes) {
  input_ = InputKind::Buffer;
  bytes_ = bytes;
  return start_threads();
}

bool ItchPipeline::start_file(const std::string& path) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    std::lock_guard<std::mutex> lock(results_mutex_);
    results_.clear();
    results_.push_back(PacketFailed(PacketReason::IoError, 0));
    return true;
  }
  const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)),
                                       std::istreambuf_iterator<char>());
  if (!input && !input.eof()) {
    std::lock_guard<std::mutex> lock(results_mutex_);
    results_.clear();
    results_.push_back(PacketFailed(PacketReason::IoError, 0));
    return true;
  }
  input_ = InputKind::File;
  bytes_ = bytes;
  return start_threads();
}

bool ItchPipeline::open_socket(const std::string& group, std::uint16_t port, const std::string& iface) {
  if (socket_fd_ >= 0) {
    close(socket_fd_);
    socket_fd_ = -1;
  }
  in_addr group_address{};
  in_addr iface_address{};
  if (inet_pton(AF_INET, group.c_str(), &group_address) != 1) {
    return false;
  }
  if (!ResolveInterface(iface, iface_address)) {
    return false;
  }
  socket_fd_ = socket(AF_INET, SOCK_DGRAM, 0);
  if (socket_fd_ < 0) {
    return false;
  }
  const int reuse = 1;
  if (setsockopt(socket_fd_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) != 0) {
    close(socket_fd_);
    socket_fd_ = -1;
    return false;
  }
  sockaddr_in bind_address{};
  bind_address.sin_family = AF_INET;
  bind_address.sin_port = htons(port);
  bind_address.sin_addr.s_addr = htonl(INADDR_ANY);
  if (bind(socket_fd_, reinterpret_cast<sockaddr*>(&bind_address), sizeof(bind_address)) != 0) {
    close(socket_fd_);
    socket_fd_ = -1;
    return false;
  }
  ip_mreq membership{};
  membership.imr_multiaddr = group_address;
  membership.imr_interface = iface_address;
  if (setsockopt(socket_fd_, IPPROTO_IP, IP_ADD_MEMBERSHIP, &membership, sizeof(membership)) != 0) {
    close(socket_fd_);
    socket_fd_ = -1;
    return false;
  }
  timeval timeout{};
  timeout.tv_sec = 0;
  timeout.tv_usec = 200000;
  if (setsockopt(socket_fd_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) != 0) {
    close(socket_fd_);
    socket_fd_ = -1;
    return false;
  }
  return true;
}

bool ItchPipeline::bind_multicast(const std::string& group, std::uint16_t port, const std::string& iface) {
  return open_socket(group, port, iface);
}

bool ItchPipeline::start_live() {
  if (socket_fd_ < 0) {
    return false;
  }
  input_ = InputKind::Live;
  return start_threads();
}

void ItchPipeline::stop() {
  stop_.store(true, std::memory_order_release);
  if (ingress_.joinable()) {
    ingress_.join();
  }
  if (matcher_.joinable()) {
    matcher_.join();
  }
  joined_.store(true, std::memory_order_release);
}

std::vector<PacketResult> ItchPipeline::results() const {
  std::lock_guard<std::mutex> lock(results_mutex_);
  return results_;
}

bool ItchPipeline::ingress_pinned_only(int core) const {
  return core == ingress_core_ && ingress_pinned_.load(std::memory_order_acquire);
}

bool ItchPipeline::matcher_pinned_only(int core) const {
  return core == matcher_core_ && matcher_pinned_.load(std::memory_order_acquire);
}

bool ItchPipeline::joined() const { return joined_.load(std::memory_order_acquire); }

void ItchPipeline::apply_command(const QueueCommand& command) {
  if (command.kind == QueueCommandKind::Add) {
    book_.add(command.id, command.side, command.price, command.quantity, command.time_in_force);
    return;
  }
  if (command.kind == QueueCommandKind::Cancel) {
    book_.cancel(command.id);
    return;
  }
  if (command.kind == QueueCommandKind::Modify) {
    book_.modify(command.id, command.new_price, command.new_quantity);
    return;
  }
  const std::optional<PooledOrderBook::OrderDetail> found = book_.find_order(command.id);
  if (!found.has_value() || command.quantity >= found->remaining) {
    book_.cancel(command.id);
    return;
  }
  book_.modify(command.id, found->price, found->remaining - command.quantity);
}

PacketResult ItchPipeline::translate_packet(std::uint64_t sequence, std::uint16_t count,
                                            const std::vector<std::vector<std::uint8_t>>& messages) {
  if (expected_.has_value() && sequence < *expected_) {
    PacketResult skipped;
    skipped.status = PacketStatus::Skipped;
    skipped.sequence = sequence;
    return skipped;
  }
  PacketResult result;
  result.sequence = sequence;
  if (expected_.has_value() && sequence > *expected_) {
    result.status = PacketStatus::Gap;
  } else {
    result.status = PacketStatus::Applied;
  }
  for (const auto& message : messages) {
    if (message.empty()) {
      result.messages.push_back(Failed(DecodeReason::Truncated));
      break;
    }
    const std::uint8_t type = message[0];
    const std::size_t length = MessageLength(type);
    if (length == 0) {
      result.messages.push_back(Failed(DecodeReason::UnknownType));
      break;
    }
    if (message.size() < length) {
      result.messages.push_back(Failed(DecodeReason::Truncated));
      break;
    }
    if (!NamedType(type)) {
      result.messages.push_back(Skipped());
      continue;
    }
    if (type == 'A' || type == 'F') {
      if (!StockMatches(symbol_, message.data() + 24)) {
        result.messages.push_back(Skipped());
        continue;
      }
      const std::uint8_t side_byte = message[19];
      if (side_byte != 'B' && side_byte != 'S') {
        result.messages.push_back(Failed(DecodeReason::InvalidSide));
        continue;
      }
      QueueCommand command;
      command.kind = QueueCommandKind::Add;
      command.id = ReadU64(message.data() + 11);
      command.side = side_byte == 'B' ? Side::Buy : Side::Sell;
      command.quantity = ReadU32(message.data() + 20);
      command.price = static_cast<Price>(ReadU32(message.data() + 32));
      command.time_in_force = TimeInForce::Gtc;
      queue_->offer(command);
      DecodeResult applied;
      applied.status = DecodeStatus::Applied;
      result.messages.push_back(applied);
      continue;
    }
    QueueCommand command;
    command.id = ReadU64(message.data() + 11);
    if (type == 'D') {
      command.kind = QueueCommandKind::Cancel;
    } else if (type == 'U') {
      command.kind = QueueCommandKind::Modify;
      command.id = ReadU64(message.data() + 11);
      command.new_quantity = ReadU32(message.data() + 27);
      command.new_price = static_cast<Price>(ReadU32(message.data() + 31));
    } else {
      command.kind = QueueCommandKind::Reduce;
      command.quantity = ReadU32(message.data() + 19);
    }
    queue_->offer(command);
    DecodeResult applied;
    applied.status = DecodeStatus::Applied;
    result.messages.push_back(applied);
  }
  expected_ = sequence + count;
  return result;
}

void ItchPipeline::apply_bytes(const std::vector<std::uint8_t>& bytes, bool one_packet) {
  if (bytes.empty()) {
    return;
  }
  std::size_t offset = 0;
  while (offset < bytes.size()) {
    if (bytes.size() - offset < 20) {
      std::lock_guard<std::mutex> lock(results_mutex_);
      results_.push_back(PacketFailed(PacketReason::BadPacket, 0));
      break;
    }
    const std::uint8_t* packet = bytes.data() + offset;
    const std::uint64_t sequence = ReadU64(packet + 10);
    const std::uint16_t count = ReadU16(packet + 18);
    std::size_t cursor = offset + 20;
    std::vector<std::vector<std::uint8_t>> messages;
    bool bad = false;
    for (std::uint16_t i = 0; i < count; ++i) {
      if (bytes.size() - cursor < 2) {
        bad = true;
        break;
      }
      const std::uint16_t length = ReadU16(bytes.data() + cursor);
      cursor += 2;
      if (bytes.size() - cursor < length) {
        bad = true;
        break;
      }
      messages.emplace_back(bytes.begin() + static_cast<std::ptrdiff_t>(cursor),
                            bytes.begin() + static_cast<std::ptrdiff_t>(cursor + length));
      cursor += length;
    }
    if (bad) {
      std::lock_guard<std::mutex> lock(results_mutex_);
      results_.push_back(PacketFailed(PacketReason::BadPacket, sequence));
      break;
    }
    if (one_packet && cursor != bytes.size()) {
      std::lock_guard<std::mutex> lock(results_mutex_);
      results_.push_back(PacketFailed(PacketReason::BadPacket, sequence));
      break;
    }
    PacketResult result = translate_packet(sequence, count, messages);
    {
      std::lock_guard<std::mutex> lock(results_mutex_);
      results_.push_back(std::move(result));
    }
    offset = cursor;
    if (one_packet) {
      break;
    }
  }
}

void ItchPipeline::ingress_main() {
  if (!pin_current(ingress_core_, ingress_pinned_)) {
    pin_failed_.store(true, std::memory_order_release);
    ingress_done_.store(true, std::memory_order_release);
    return;
  }
  if (input_ == InputKind::Live) {
    while (!stop_.load(std::memory_order_acquire)) {
      std::vector<std::uint8_t> bytes(65536);
      const ssize_t received = recvfrom(socket_fd_, bytes.data(), bytes.size(), 0, nullptr, nullptr);
      if (received < 0) {
        continue;
      }
      bytes.resize(static_cast<std::size_t>(received));
      apply_bytes(bytes, true);
    }
  } else {
    apply_bytes(bytes_, false);
  }
  ingress_done_.store(true, std::memory_order_release);
}

void ItchPipeline::matcher_main() {
  if (!pin_current(matcher_core_, matcher_pinned_)) {
    pin_failed_.store(true, std::memory_order_release);
    return;
  }
  while (true) {
    const std::optional<QueueCommand> command = queue_->take();
    if (command.has_value()) {
      apply_command(*command);
      continue;
    }
    if (ingress_done_.load(std::memory_order_acquire) && queue_->empty()) {
      break;
    }
    std::this_thread::sleep_for(std::chrono::microseconds(50));
  }
}

}  // namespace lob
