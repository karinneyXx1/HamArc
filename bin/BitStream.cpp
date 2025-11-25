#include "BitStream.h"

namespace hamarc {

BitStream::BitStream(std::ifstream* in)
    : mode(Mode::Read),
      in_stream(in),
      out_stream(nullptr),
      read_buffer(0),
      read_bit_pos(8),
      write_buffer(0),
      write_bit_pos(0),
      in_buf_pos(0),
      in_buf_size(0) {}

BitStream::BitStream(std::ofstream* out)
    : mode(Mode::Write),
      in_stream(nullptr),
      out_stream(out),
      read_buffer(0),
      read_bit_pos(8),
      write_buffer(0),
      write_bit_pos(0),
      in_buf_pos(0),
      in_buf_size(0) {}

void BitStream::EnsureMode(Mode expected) const {
  if (mode != expected) {
    throw std::runtime_error("BitStream: wrong mode (read/write mismatch)");
  }
}

bool BitStream::refillBuffer() {
  in_buf_size =
      in_stream->read(reinterpret_cast<char*>(in_buffer), BUF_SIZE).gcount();
  in_buf_pos = 0;
  return in_buf_size > 0;
}

bool BitStream::ReadBit(bool& outBit) {
  EnsureMode(Mode::Read);

  if (read_bit_pos >= 8) {
    if (in_buf_pos >= in_buf_size) {
      if (!refillBuffer()) return false;
    }
    read_buffer = in_buffer[in_buf_pos++];
    read_bit_pos = 0;
  }

  outBit = (read_buffer >> (7 - read_bit_pos)) & 1;
  read_bit_pos++;
  return true;
}

bool BitStream::ReadBits(std::vector<bool>& outBits, size_t count) {
  EnsureMode(Mode::Read);

  outBits.clear();
  outBits.reserve(count);

  bool bit;
  for (size_t i = 0; i < count; i++) {
    if (!ReadBit(bit)) {
      return !outBits.empty();
    }
    outBits.push_back(bit);
  }
  return true;
}

void BitStream::FlushByte() {
  out_stream->put(static_cast<char>(write_buffer));
  write_buffer = 0;
  write_bit_pos = 0;
}

void BitStream::WriteBit(bool bit) {
  EnsureMode(Mode::Write);
  write_buffer = (write_buffer << 1) | (bit ? 1 : 0);
  write_bit_pos++;
  if (write_bit_pos == 8) {
    FlushByte();
  }
}

void BitStream::WriteBits(const std::vector<bool>& bits) {
  for (bool b : bits) WriteBit(b);
}

void BitStream::Flush() {
  EnsureMode(Mode::Write);

  if (write_bit_pos > 0) {
    write_buffer <<= (8 - write_bit_pos);
    FlushByte();
  }
}

}  // namespace hamarc