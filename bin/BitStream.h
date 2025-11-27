#pragma once
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace hamarc {

class BitStream {
 public:
  enum class Mode { kRead, kWrite };

  explicit BitStream(std::ifstream* input);
  explicit BitStream(std::ofstream* output);

  bool ReadBit(bool& out_bit);
  bool ReadBits(std::vector<bool>& out_bits, size_t count);

  void WriteBit(bool bit);
  void WriteBits(const std::vector<bool>& bits);

  void Flush();

 private:
  Mode mode_;
  std::ifstream* in_stream_;
  std::ofstream* out_stream_;

  uint8_t read_buffer_;
  int read_bit_pos_;

  uint8_t write_buffer_;
  int write_bit_pos_;

  static constexpr size_t buf_size_ = 4096;
  uint8_t in_buffer_[buf_size_];
  size_t in_buf_pos_;
  size_t in_buf_size_;

  void EnsureMode(Mode expected) const;
  bool RefillBuffer();
  void FlushByte();
};

}  // namespace hamarc