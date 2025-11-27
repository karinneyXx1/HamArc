#include "BitStream.h"

#include <cstddef>
#include <stdexcept>
#include <vector>

#include "fstream"

namespace hamarc {

BitStream::BitStream(std::ifstream* input)
    : mode_(Mode::kRead),
      in_stream_(input),
      out_stream_(nullptr),
      read_buffer_(0),
      read_bit_pos_(8),
      write_buffer_(0),
      write_bit_pos_(0),
      in_buf_pos_(0),
      in_buf_size_(0) {}

BitStream::BitStream(std::ofstream* output)
    : mode_(Mode::kWrite),
      in_stream_(nullptr),
      out_stream_(output),
      read_buffer_(0),
      read_bit_pos_(8),
      write_buffer_(0),
      write_bit_pos_(0),
      in_buf_pos_(0),
      in_buf_size_(0) {}

void BitStream::EnsureMode(Mode expected) const {
  if (mode_ != expected) {
    throw std::runtime_error("BitStream: wrong mode_ (read/write mismatch)");
  }
}

bool BitStream::RefillBuffer() {
  in_buf_size_ =
      in_stream_->read(reinterpret_cast<char*>(in_buffer_), buf_size_).gcount();
  in_buf_pos_ = 0;
  return in_buf_size_ > 0;
}

bool BitStream::ReadBit(bool& out_bit) {
  EnsureMode(Mode::kRead);

  if (read_bit_pos_ >= 8) {
    if (in_buf_pos_ >= in_buf_size_) {
      if (!RefillBuffer()) return false;
    }
    read_buffer_ = in_buffer_[in_buf_pos_++];
    read_bit_pos_ = 0;
  }

  out_bit = (read_buffer_ >> (7 - read_bit_pos_)) & 1;
  read_bit_pos_++;
  return true;
}

bool BitStream::ReadBits(std::vector<bool>& out_bits, size_t count) {
  EnsureMode(Mode::kRead);

  out_bits.clear();
  out_bits.reserve(count);

  bool bit;
  for (size_t i = 0; i < count; i++) {
    if (!ReadBit(bit)) {
      return !out_bits.empty();
    }
    out_bits.push_back(bit);
  }
  return true;
}

void BitStream::FlushByte() {
  out_stream_->put(static_cast<char>(write_buffer_));
  write_buffer_ = 0;
  write_bit_pos_ = 0;
}

void BitStream::WriteBit(bool bit) {
  EnsureMode(Mode::kWrite);
  write_buffer_ = (write_buffer_ << 1) | (bit ? 1 : 0);
  write_bit_pos_++;
  if (write_bit_pos_ == 8) {
    FlushByte();
  }
}

void BitStream::WriteBits(const std::vector<bool>& bits) {
  for (bool b : bits) WriteBit(b);
}

void BitStream::Flush() {
  EnsureMode(Mode::kWrite);

  if (write_bit_pos_ > 0) {
    write_buffer_ <<= (8 - write_bit_pos_);
    FlushByte();
  }
}

}  // namespace hamarc