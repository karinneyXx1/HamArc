#pragma once
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace hamarc {

class HammingEncoder {
 public:
  explicit HammingEncoder(uint8_t data_bits_count,
                          bool use_global_parity = true);
  std::vector<bool> Encode(const std::vector<bool>& data) const;
  std::pair<std::vector<bool>, bool> Decode(
      const std::vector<bool>& code) const;

  bool EncodeFile(std::ifstream& input, std::ofstream& output,
                  size_t& last_block_bits) const;

  std::pair<bool, size_t> DecodeFile(std::ifstream& input,
                                     std::ofstream& output,
                                     size_t last_block_bits) const;

  uint8_t GetDataBits() const { return k_; }

  uint8_t GetParityBits() const { return r_; }

  uint8_t GetCodeBits() const { return n_; }

 private:
  uint8_t k_;
  uint8_t r_;
  uint8_t n_;
  bool global_parity_enabled_;
  bool ComputeParity(const std::vector<bool>& bits, int mask) const;
};
}  // namespace hamarc