#include "BitStream.h"

namespace hamarc {
BitStream::BitStream(std::ifstream* in)
    : mode(Mode::Read),
      inStream(in),
      outStream(nullptr),
      readBuffer(0),
      readBitPos(8),
      writeBuffer(0),
      writeBitPos(0) {}

BitStream::BitStream(std::ofstream* out)
    : mode(Mode::Write),
      inStream(nullptr),
      outStream(out),
      readBuffer(0),
      readBitPos(8),
      writeBuffer(0),
      writeBitPos(0) {}

void BitStream::ensureMode(Mode expected) const {
  if (mode != expected) {
    throw std::runtime_error("BitStream: wrong mode (read/write mismatch)");
  }
}

bool BitStream::refillByte() {
  char c;
  if (!inStream->get(c)) return false;
  readBuffer = static_cast<uint8_t>(c);
  readBitPos = 0;
  return true;
}

void BitStream::flushByte() {
  outStream->put(static_cast<char>(writeBuffer));
  writeBuffer = 0;
  writeBitPos = 0;
}

// ====================== ЧТЕНИЕ ======================
bool BitStream::readBit(bool& outBit) {
  ensureMode(Mode::Read);
  if (readBitPos >= 8) {
    if (!refillByte()) {
      return false;
    }
  }
  outBit = (readBuffer >> (7 - readBitPos) & 1);
  readBitPos++;
  return true;
}

bool BitStream::readBits(std::vector<bool>& outBits, size_t count) {
  ensureMode(Mode::Read);

  outBits.clear();
  outBits.reserve(count);

  bool bit;
  for (size_t i = 0; i < count; i++) {
    if (!readBit(bit)) {
      // если не прочитали ни одного бита → EOF, иначе частичный блок
      return !outBits.empty();
    }
    outBits.push_back(bit);
  }
  return true;
}

// ====================== ЗАПИСЬ ======================
void BitStream::writeBit(bool bit) {
  ensureMode(Mode::Write);
  writeBuffer = (writeBuffer << 1) | (bit ? 1 : 0);
  writeBitPos++;
  if (writeBitPos == 8) {
    flushByte();
  }
}

void BitStream::writeBits(const std::vector<bool>& bits) {
  for (bool b : bits) writeBit(b);
}

void BitStream::flush() {
  ensureMode(Mode::Write);

  if (writeBitPos > 0) {
    writeBuffer <<= (8 - writeBitPos);
    flushByte();
  }
}
}  // namespace hamarc