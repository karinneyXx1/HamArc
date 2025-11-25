#pragma once
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace hamarc {

class BitStream {
 public:
  enum class Mode { Read, Write };

  explicit BitStream(std::ifstream* input);
  explicit BitStream(std::ofstream* output);

  bool ReadBit(bool& out_bit);
  bool ReadBits(std::vector<bool>& out_bits, size_t count);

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

  static constexpr size_t kBufSize = 4096;
  uint8_t in_buffer[kBufSize];
  size_t in_buf_pos;
  size_t in_buf_size;

  void EnsureMode(Mode expected) const;
  bool RefillBuffer();
  void FlushByte();
};

}  // namespace hamarc