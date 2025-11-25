#pragma once
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace hamarc {

class BitStream {
 public:
  enum class Mode { Read, Write };

  explicit BitStream(std::ifstream* in);
  explicit BitStream(std::ofstream* out);

  bool ReadBit(bool& outBit);
  bool ReadBits(std::vector<bool>& outBits, size_t count);

  void WriteBit(bool bit);
  void WriteBits(const std::vector<bool>& bits);

  void Flush();

 private:
  Mode mode;
  std::ifstream* in_stream;
  std::ofstream* out_stream;

  uint8_t read_buffer;
  int read_bit_pos;

  uint8_t write_buffer;
  int write_bit_pos;

  static constexpr size_t BUF_SIZE = 4096;
  uint8_t in_buffer[BUF_SIZE];
  size_t in_buf_pos;
  size_t in_buf_size;

  void EnsureMode(Mode expected) const;
  bool refillBuffer();
  void FlushByte();
};

}  // namespace hamarc