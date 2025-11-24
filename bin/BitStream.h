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

  bool readBit(bool& outBit);
  bool readBits(std::vector<bool>& outBits, size_t count);

  void writeBit(bool bit);
  void writeBits(const std::vector<bool>& bits);

  void flush();

 private:
  Mode mode;
  std::ifstream* inStream;
  std::ofstream* outStream;

  uint8_t readBuffer;
  int readBitPos;

  uint8_t writeBuffer;
  int writeBitPos;

  // Внутренние методы
  void ensureMode(Mode expected) const;
  bool refillByte();
  void flushByte();
};
}  // namespace hamarc