#include "HammingEncoder.h"

#include "BitStream.h"

namespace hamarc {

HammingEncoder::HammingEncoder(uint8_t data_bits_count, bool use_global_parity)
    : k(data_bits_count), global_parity_enabled(use_global_parity) {
  if (k == 0) {
    throw std::invalid_argument("HammingEncoder: data_bits_count must be > 0");
  }

  // Находим минимальное r: 2^r >= k + r + 1
  r = 0;
  while ((1u << r) < (k + r + 1)) {
    ++r;
  }

  // Общий размер кодового слова: k + r (+1 для глобальной чётности)
  n = static_cast<uint8_t>(k + r + (global_parity_enabled ? 1 : 0));
}

bool HammingEncoder::ComputeParity(const std::vector<bool>& code,
                                   int mask) const {
  bool p = false;
  int data_end = n - (global_parity_enabled ? 1 : 0);

  for (int pos = 1; pos <= data_end; ++pos) {
    if (pos & mask) {
      p ^= code[pos - 1];
    }
  }
  return p;
}

std::vector<bool> HammingEncoder::Encode(const std::vector<bool>& data) const {
  if (data.size() != k) {
    throw std::invalid_argument("HammingEncoder::Encode() input size != k");
  }

  std::vector<bool> code(n, false);

  int data_index = 0;
  int data_end = n - (global_parity_enabled ? 1 : 0);
  for (int pos = 1; pos <= data_end; ++pos) {
    if ((pos & (pos - 1)) != 0) {
      code[pos - 1] = data[data_index++];
    }
  }

  for (int i = 0; i < r; ++i) {
    int mask = 1 << i;
    bool p = ComputeParity(code, mask);
    code[mask - 1] = p;
  }

  if (global_parity_enabled) {
    bool p0 = false;
    for (int i = 0; i < n - 1; ++i) {
      p0 ^= code[i];
    }
    code[n - 1] = p0;
  }

  return code;
}

std::pair<std::vector<bool>, bool> HammingEncoder::Decode(
    const std::vector<bool>& code) const {
  if (code.size() != n) {
    throw std::invalid_argument("HammingEncoder::Decode() input size != n");
  }

  std::vector<bool> c = code;

  int data_end = n - (global_parity_enabled ? 1 : 0);

  int syndrome = 0;
  for (int i = 0; i < r; ++i) {
    int mask = 1 << i;
    if (ComputeParity(c, mask)) {
      syndrome |= mask;
    }
  }

  bool global_parity = false;
  if (global_parity_enabled) {
    for (bool b : c) {
      global_parity ^= b;
    }
  }

  bool success = true;

  if (global_parity_enabled) {
    if (syndrome == 0 && !global_parity) {
    } else if (syndrome != 0 && global_parity) {
      int error_pos = syndrome;
      if (error_pos >= 1 && error_pos <= data_end) {
        c[error_pos - 1] = !c[error_pos - 1];
      } else {
        success = false;
      }
    } else if (syndrome == 0 && global_parity) {
    } else if (syndrome != 0 && !global_parity) {
      success = false;
    }
  } else {
    if (syndrome != 0) {
      int error_pos = syndrome;
      if (error_pos >= 1 && error_pos <= data_end) {
        c[error_pos - 1] = !c[error_pos - 1];
      }
    }
  }

  std::vector<bool> decoded;
  decoded.reserve(k);

  for (int pos = 1; pos <= data_end; ++pos) {
    if ((pos & (pos - 1)) != 0) {
      decoded.push_back(c[pos - 1]);
    }
  }

  return {decoded, success};
}

bool HammingEncoder::EncodeFile(std::ifstream& input, std::ofstream& output,
                                size_t& last_block_bits) const {
  BitStream bit_stream_input(&input);
  BitStream bit_stream_output(&output);

  std::vector<bool> data_bits;
  data_bits.reserve(k);

  last_block_bits = 0;

  while (true) {
    if (!bit_stream_input.ReadBits(data_bits, k)) {
      break;
    }

    if (data_bits.size() < k) {
      last_block_bits = data_bits.size();
      data_bits.resize(k, false);
    }

    auto encoded = Encode(data_bits);
    bit_stream_output.WriteBits(encoded);

    if (last_block_bits > 0) {
      break;
    }
  }

  bit_stream_output.Flush();
  return true;
}

std::pair<bool, size_t> HammingEncoder::DecodeFile(
    std::ifstream& input, std::ofstream& output, size_t last_block_bits) const {
  BitStream bit_stream_input(&input);

  std::vector<bool> codeword;
  codeword.reserve(n);

  std::vector<bool> all_bits;
  size_t total_corrected_errors = 0;
  bool overall_success = true;

  while (true) {
    if (!bit_stream_input.ReadBits(codeword, n)) {
      break;
    }
    if (codeword.size() != n) {
      break;
    }
    auto [decoded, ok] = Decode(codeword);

    if (!ok) {
      overall_success = false;
    } else {
      auto reencoded = Encode(decoded);
      if (reencoded != codeword) {
        total_corrected_errors++;
      }
    }

    all_bits.insert(all_bits.end(), decoded.begin(), decoded.end());
  }

  if (!overall_success) {
    return {false, total_corrected_errors};
  }

  if (last_block_bits != 0 && last_block_bits < k) {
    size_t pad_bits = k - last_block_bits;
    if (all_bits.size() >= pad_bits) {
      all_bits.resize(all_bits.size() - pad_bits);
    }
  }

  size_t i = 0;
  while (i + 7 < all_bits.size()) {
    uint8_t byte = 0;
    for (int b = 0; b < 8; ++b, ++i) {
      byte = static_cast<uint8_t>((byte << 1) | (all_bits[i] ? 1 : 0));
    }
    output.put(static_cast<char>(byte));
  }

  return {true, total_corrected_errors};
}

}  // namespace hamarc
