#include "HammingEncoder.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "BitStream.h"

namespace hamarc {

using BitBlock = std::uint64_t;
using CodeBlock = std::uint64_t;

namespace {

CodeBlock FastEncodeBlock(BitBlock data, uint8_t k, uint8_t r, uint8_t n,
                          bool global_parity) {
  CodeBlock code = 0;
  const int data_end = n - (global_parity ? 1 : 0);

  int data_pos = 0;
  for (int pos = 1; pos <= data_end; ++pos) {
    if ((pos & (pos - 1)) != 0) {
      bool bit = (data >> (k - 1 - data_pos)) & 1;
      code |= (CodeBlock(bit) << (n - pos));
      ++data_pos;
    }
  }

  for (int i = 0; i < r; ++i) {
    int mask = 1 << i;
    bool parity = false;

    for (int pos = 1; pos <= data_end; ++pos) {
      if (pos & mask) {
        parity ^= (code >> (n - pos)) & 1;
      }
    }
    code |= (CodeBlock(parity) << (n - mask));
  }

  if (global_parity) {
#ifdef __GNUG__
    bool p0 = __builtin_parityll(code);
#else
    CodeBlock tmp = code;
    bool p0 = false;
    while (tmp) {
      p0 ^= (tmp & 1);
      tmp >>= 1;
    }
#endif
    code = (code & ~CodeBlock(1)) | CodeBlock(p0);
  }

  return code;
}

std::pair<BitBlock, bool> FastDecodeBlock(CodeBlock code, uint8_t k, uint8_t r,
                                          uint8_t n, bool global_parity) {
  const int data_end = n - (global_parity ? 1 : 0);

  int syndrome = 0;
  for (int i = 0; i < r; ++i) {
    int mask = 1 << i;
    bool parity = false;

    for (int pos = 1; pos <= data_end; ++pos) {
      if (pos & mask) {
        parity ^= (code >> (n - pos)) & 1;
      }
    }
    if (parity) syndrome |= mask;
  }

  bool global_p = false;
  if (global_parity) {
#ifdef __GNUG__
    global_p = __builtin_parityll(code);
#else
    CodeBlock tmp = code;
    while (tmp) {
      global_p ^= (tmp & 1);
      tmp >>= 1;
    }
#endif
  }

  bool success = true;

  if (global_parity) {
    if (syndrome != 0 && global_p) {
      if (syndrome >= 1 && syndrome <= data_end) {
        code ^= (CodeBlock(1) << (n - syndrome));
      } else {
        success = false;
      }
    } else if (syndrome != 0 && !global_p) {
      success = false;
    }
  } else {
    if (syndrome != 0 && syndrome >= 1 && syndrome <= data_end) {
      code ^= (CodeBlock(1) << (n - syndrome));
    }
  }

  BitBlock data = 0;
  int data_pos = 0;
  for (int pos = 1; pos <= data_end; ++pos) {
    if ((pos & (pos - 1)) != 0) {
      bool bit = (code >> (n - pos)) & 1;
      data |= (BitBlock(bit) << (k - 1 - data_pos));
      ++data_pos;
    }
  }

  return {data, success};
}

}  // namespace

HammingEncoder::HammingEncoder(uint8_t data_bits_count, bool use_global_parity)
    : k(data_bits_count), global_parity_enabled(use_global_parity) {
  if (k == 0) {
    throw std::invalid_argument("HammingEncoder: data_bits_count must be > 0");
  }

  r = 0;
  while ((1u << r) < (k + r + 1)) {
    ++r;
  }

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
  if (n > 64) {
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

  const size_t BUFFER_SIZE = 128 * 1024;
  std::vector<uint8_t> output_buffer(BUFFER_SIZE);
  size_t output_bit_pos = 0;

  BitStream bit_stream_input(&input);
  last_block_bits = 0;

  auto write_to_buffer = [&](CodeBlock code_block, int num_bits) {
    for (int i = num_bits - 1; i >= 0; --i) {
      bool bit = (code_block >> i) & 1;

      if (output_bit_pos >= BUFFER_SIZE * 8) {
        output.write(reinterpret_cast<const char*>(output_buffer.data()),
                     BUFFER_SIZE);
        output_bit_pos = 0;
        std::memset(output_buffer.data(), 0, BUFFER_SIZE);
      }

      size_t byte_idx = output_bit_pos / 8;
      size_t bit_idx = output_bit_pos % 8;
      if (bit) {
        output_buffer[byte_idx] |= (1 << (7 - bit_idx));
      }
      output_bit_pos++;
    }
  };

  std::vector<bool> data_bits;
  data_bits.reserve(k);

  while (true) {
    if (!bit_stream_input.ReadBits(data_bits, k)) {
      break;
    }

    if (data_bits.size() < k) {
      last_block_bits = data_bits.size();
      data_bits.resize(k, false);
    }

    BitBlock data_block = 0;
    for (size_t i = 0; i < k; ++i) {
      if (data_bits[i]) {
        data_block |= (BitBlock(1) << (k - 1 - i));
      }
    }

    CodeBlock code_block =
        FastEncodeBlock(data_block, k, r, n, global_parity_enabled);

    write_to_buffer(code_block, n);

    if (last_block_bits > 0) {
      break;
    }
  }

  if (output_bit_pos > 0) {
    size_t bytes_to_write = (output_bit_pos + 7) / 8;
    output.write(reinterpret_cast<const char*>(output_buffer.data()),
                 bytes_to_write);
  }

  return true;
}

std::pair<bool, size_t> HammingEncoder::DecodeFile(
    std::ifstream& input, std::ofstream& output, size_t last_block_bits) const {
  if (n > 64) {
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

    BitStream bit_stream_output(&output);
    bit_stream_output.WriteBits(all_bits);
    bit_stream_output.Flush();

    return {true, total_corrected_errors};
  }

  const size_t BUFFER_SIZE = 128 * 1024;
  std::vector<uint8_t> output_buffer(BUFFER_SIZE);
  size_t output_bit_pos = 0;

  BitStream bit_stream_input(&input);
  size_t total_corrected_errors = 0;
  bool overall_success = true;

  auto write_decoded = [&](BitBlock data_block, size_t bits_to_write) {
    for (size_t i = 0; i < bits_to_write; ++i) {
      bool bit = (data_block >> (k - 1 - i)) & 1;

      if (output_bit_pos >= BUFFER_SIZE * 8) {
        output.write(reinterpret_cast<const char*>(output_buffer.data()),
                     BUFFER_SIZE);
        output_bit_pos = 0;
        std::memset(output_buffer.data(), 0, BUFFER_SIZE);
      }

      size_t byte_idx = output_bit_pos / 8;
      size_t bit_idx = output_bit_pos % 8;
      if (bit) {
        output_buffer[byte_idx] |= (1 << (7 - bit_idx));
      }
      output_bit_pos++;
    }
  };

  std::vector<bool> codeword_bits;
  codeword_bits.reserve(n);

  std::vector<BitBlock> decoded_blocks;

  while (true) {
    if (!bit_stream_input.ReadBits(codeword_bits, n)) {
      break;
    }
    if (codeword_bits.size() != n) {
      break;
    }
    CodeBlock code_block = 0;
    for (size_t i = 0; i < n; ++i) {
      if (codeword_bits[i]) {
        code_block |= (CodeBlock(1) << (n - 1 - i));
      }
    }

    auto [data_block, ok] =
        FastDecodeBlock(code_block, k, r, n, global_parity_enabled);

    if (!ok) {
      overall_success = false;
      break;
    }

    CodeBlock reencoded =
        FastEncodeBlock(data_block, k, r, n, global_parity_enabled);
    if (reencoded != code_block) {
      total_corrected_errors++;
    }

    decoded_blocks.push_back(data_block);
  }

  if (!overall_success) {
    return {false, total_corrected_errors};
  }

  for (size_t i = 0; i < decoded_blocks.size(); ++i) {
    size_t bits_to_write = k;
    if (i == decoded_blocks.size() - 1 && last_block_bits > 0 &&
        last_block_bits < k) {
      bits_to_write = last_block_bits;
    }
    write_decoded(decoded_blocks[i], bits_to_write);
  }

  if (output_bit_pos > 0) {
    size_t bytes_to_write = (output_bit_pos + 7) / 8;
    output.write(reinterpret_cast<const char*>(output_buffer.data()),
                 bytes_to_write);
  }

  return {true, total_corrected_errors};
}

}  // namespace hamarc