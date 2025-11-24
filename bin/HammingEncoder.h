#pragma once
#include <cstdint>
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

  bool EncodeFile(std::ifstream& in, std::ofstream& out,
                  size_t& last_block_bits) const;

  std::pair<bool, size_t> DecodeFile(std::ifstream& in, std::ofstream& out,
                                     size_t last_block_bits) const;

  uint8_t GetDataBits() const { return k; }

  uint8_t GetParityBits() const { return r; }

  uint8_t GetCodeBits() const { return n; }

 private:
  // Количество информационных бит
  uint8_t k;
  // Количество проверочных бит
  uint8_t r;
  // Общий размер кодового слова
  uint8_t n;
  bool global_parity_enabled;
  bool ComputeParity(const std::vector<bool>& bits, int mask) const;
};
}  // namespace hamarc