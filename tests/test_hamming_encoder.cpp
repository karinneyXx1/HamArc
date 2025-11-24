#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <random>

#include "BitStream.h"
#include "HammingEncoder.h"

using namespace hamarc;

class HammingEncoderTest : public ::testing::Test {
 protected:
  void SetUp() override {}

  void expectVectorsEqual(const std::vector<bool>& expected,
                          const std::vector<bool>& actual) {
    EXPECT_EQ(expected.size(), actual.size());
    for (size_t i = 0; i < expected.size(); i++) {
      EXPECT_EQ(expected[i], actual[i]) << "at position " << i;
    }
  }

  std::vector<bool> generateRandomData(uint8_t size) {
    std::vector<bool> data(size);
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(0, 1);

    for (uint8_t i = 0; i < size; i++) {
      data[i] = distrib(gen);
    }
    return data;
  }
};

TEST_F(HammingEncoderTest, ConstructorAndParameters) {
  HammingEncoder encoder(4, true);
  EXPECT_EQ(encoder.getDataBits(), 4);
  EXPECT_EQ(encoder.getParityBits(), 3);
  EXPECT_EQ(encoder.getCodeBits(), 8);

  HammingEncoder encoder2(4, false);
  EXPECT_EQ(encoder2.getDataBits(), 4);
  EXPECT_EQ(encoder2.getParityBits(), 3);
  EXPECT_EQ(encoder2.getCodeBits(), 7);
}

TEST_F(HammingEncoderTest, ConstructorExceptions) {
  EXPECT_THROW(HammingEncoder(0, true), std::invalid_argument);
}

TEST_F(HammingEncoderTest, EncodeDecodeExceptions) {
  HammingEncoder encoder(4, true);
  std::vector<bool> wrongSizeData = {true, false, true};

  EXPECT_THROW(encoder.encode(wrongSizeData), std::invalid_argument);

  std::vector<bool> wrongSizeCode = {true, false, true, false,
                                     true, false, true};
  EXPECT_THROW(encoder.decode(wrongSizeCode), std::invalid_argument);
}

TEST_F(HammingEncoderTest, EncodeDecodeNoErrorsSECDED) {
  HammingEncoder encoder(4, true);

  std::vector<bool> data = {true, false, true, false};
  auto encoded = encoder.encode(data);

  EXPECT_EQ(encoded.size(), encoder.getCodeBits());

  auto [decoded, success] = encoder.decode(encoded);

  EXPECT_TRUE(success);
  expectVectorsEqual(data, decoded);
}

TEST_F(HammingEncoderTest, EncodeDecodeNoErrorsNoSECDED) {
  HammingEncoder encoder(4, false);

  std::vector<bool> data = {false, true, false, true};
  auto encoded = encoder.encode(data);

  EXPECT_EQ(encoded.size(), encoder.getCodeBits());

  auto [decoded, success] = encoder.decode(encoded);

  EXPECT_TRUE(success);
  expectVectorsEqual(data, decoded);
}

TEST_F(HammingEncoderTest, SingleErrorCorrectionNoSECDED) {
  HammingEncoder encoder(4, false);

  std::vector<bool> data = {true, false, true, true};
  auto encoded = encoder.encode(data);

  for (size_t i = 0; i < encoded.size(); ++i) {
    auto corrupted = encoded;
    corrupted[i] = !corrupted[i];

    auto [decoded, success] = encoder.decode(corrupted);

    EXPECT_TRUE(success) << "bit " << i;
    expectVectorsEqual(data, decoded);
  }
}

TEST_F(HammingEncoderTest, AllSingleBitErrorsSECDED) {
  HammingEncoder encoder(4, true);

  std::vector<bool> data = {true, false, true, true};
  auto encoded = encoder.encode(data);

  for (size_t i = 0; i < encoded.size(); ++i) {
    auto corrupted = encoded;
    corrupted[i] = !corrupted[i];

    auto [decoded, success] = encoder.decode(corrupted);

    EXPECT_TRUE(success) << "bit " << i;
    expectVectorsEqual(data, decoded);
  }
}

TEST_F(HammingEncoderTest, SingleErrorForDifferentDataSizesSECDED) {
  std::vector<uint8_t> dataSizes = {1, 2, 4, 8, 11, 16};

  for (auto size : dataSizes) {
    HammingEncoder encoder(size, true);
    auto data = generateRandomData(size);

    auto encoded = encoder.encode(data);
    for (size_t bit = 0; bit < encoded.size(); ++bit) {
      auto corrupted = encoded;
      corrupted[bit] = !corrupted[bit];

      auto [decoded, success] = encoder.decode(corrupted);

      EXPECT_TRUE(success) << "Failed for size=" << (int)size << " bit=" << bit;
      expectVectorsEqual(data, decoded);
    }
  }
}

TEST_F(HammingEncoderTest, DoubleErrorDetectionSECDED_FullAndRandom) {
  // k = small → full check
  std::vector<uint8_t> smallK = {1, 2, 4};

  for (uint8_t k : smallK) {
    HammingEncoder encoder(k, true);
    auto data = generateRandomData(k);

    auto encoded = encoder.encode(data);
    size_t n = encoded.size();

    // Полный перебор i < j
    for (size_t i = 0; i < n; i++) {
      for (size_t j = i + 1; j < n; j++) {
        auto corrupted = encoded;
        corrupted[i] = !corrupted[i];
        corrupted[j] = !corrupted[j];

        auto [decoded, success] = encoder.decode(corrupted);

        EXPECT_FALSE(success) << "double error not detected for k=" << (int)k
                              << " bits: (" << i << "," << j << ")";
      }
    }
  }

  // ------------------------------------------------------------------
  // k = medium → random pairs, чтобы не было O(n²) нагрузки
  // ------------------------------------------------------------------

  std::vector<uint8_t> mediumK = {8, 11, 16};

  std::random_device rd;
  std::mt19937 gen(rd());

  for (uint8_t k : mediumK) {
    HammingEncoder encoder(k, true);
    auto data = generateRandomData(k);

    auto encoded = encoder.encode(data);
    size_t n = encoded.size();

    std::uniform_int_distribution<size_t> dist(0, n - 1);

    const int RANDOM_TRIALS = 100;

    for (int t = 0; t < RANDOM_TRIALS; t++) {
      size_t i = dist(gen);
      size_t j = dist(gen);
      if (i == j) continue;

      if (j < i) std::swap(i, j);

      auto corrupted = encoded;
      corrupted[i] = !corrupted[i];
      corrupted[j] = !corrupted[j];

      auto [decoded, success] = encoder.decode(corrupted);

      EXPECT_FALSE(success)
          << "random double error not detected for k=" << (int)k << " bits: ("
          << i << "," << j << ")";
    }
  }
}

TEST_F(HammingEncoderTest, GlobalParityBitError) {
  HammingEncoder encoder(4, true);

  std::vector<bool> data = {true, true, false, false};
  auto encoded = encoder.encode(data);

  auto corrupted = encoded;
  corrupted[corrupted.size() - 1] = !corrupted[corrupted.size() - 1];

  auto [decoded, success] = encoder.decode(corrupted);

  EXPECT_TRUE(success);
  expectVectorsEqual(data, decoded);
}

TEST_F(HammingEncoderTest, DifferentDataSizes) {
  std::vector<uint8_t> dataSizes = {1, 2, 4, 8, 11, 16};

  for (auto size : dataSizes) {
    HammingEncoder encoder(size, true);
    auto data = generateRandomData(size);

    auto encoded = encoder.encode(data);
    auto [decoded, success] = encoder.decode(encoded);

    EXPECT_TRUE(success) << "Failed for data size: " << static_cast<int>(size);
    expectVectorsEqual(data, decoded);
  }
}

TEST_F(HammingEncoderTest, MultipleRandomTests) {
  const int NUM_TESTS = 100;
  HammingEncoder encoder(8, true);

  for (int i = 0; i < NUM_TESTS; i++) {
    auto data = generateRandomData(8);
    auto encoded = encoder.encode(data);
    auto [decoded, success] = encoder.decode(encoded);

    EXPECT_TRUE(success);
    expectVectorsEqual(data, decoded);
  }
}

TEST_F(HammingEncoderTest, InformationBitsPositions) {
  HammingEncoder encoder(4, false);

  std::vector<bool> data = {true, false, true, false};
  auto encoded = encoder.encode(data);
  std::vector<size_t> infoPositions = {3, 5, 6, 7};

  for (size_t i = 0; i < infoPositions.size(); i++) {
    EXPECT_EQ(encoded[infoPositions[i] - 1], data[i])
        << "Information bit at position " << infoPositions[i]
        << " (0-indexed: " << (infoPositions[i] - 1) << ")";
  }
}

TEST_F(HammingEncoderTest, MinimumDataSize) {
  HammingEncoder encoder(1, true);

  std::vector<bool> data = {true};
  auto encoded = encoder.encode(data);

  EXPECT_EQ(encoded.size(), 4);

  auto [decoded, success] = encoder.decode(encoded);

  EXPECT_TRUE(success);
  expectVectorsEqual(data, decoded);
}

TEST_F(HammingEncoderTest, KnownValues) {
  HammingEncoder encoder(4, false);

  std::vector<bool> data = {true, true, false, true};
  auto encoded = encoder.encode(data);

  EXPECT_EQ(encoded.size(), 7);

  auto [decoded, success] = encoder.decode(encoded);

  EXPECT_TRUE(success);
  expectVectorsEqual(data, decoded);
}

TEST_F(HammingEncoderTest, ParityBitError) {
  HammingEncoder encoder(4, true);

  std::vector<bool> data = {false, false, true, true};
  auto encoded = encoder.encode(data);

  auto corrupted = encoded;
  corrupted[0] = !corrupted[0];

  auto [decoded, success] = encoder.decode(corrupted);

  EXPECT_TRUE(success);
  expectVectorsEqual(data, decoded);
}

TEST_F(HammingEncoderTest, ParityAndCodeBitsForVariousK) {
  struct Case {
    uint8_t k;
    uint8_t expectedR;
    uint8_t expectedNNoSecded;
  };
  std::vector<Case> cases = {{1, 2, 3}, {4, 3, 7}, {11, 4, 15}, {26, 5, 31}};

  for (const auto& c : cases) {
    HammingEncoder encNoSec(c.k, false);
    HammingEncoder encSec(c.k, true);

    EXPECT_EQ(encNoSec.getParityBits(), c.expectedR);
    EXPECT_EQ(encNoSec.getCodeBits(), c.expectedNNoSecded);
    EXPECT_EQ(encSec.getCodeBits(), c.expectedNNoSecded + 1);
  }
}

// =================== Кодирование/Декодирование файлов ===================
namespace fs = std::filesystem;
using namespace hamarc;

static bool filesEqual(const fs::path& a, const fs::path& b) {
  std::ifstream fa(a, std::ios::binary);
  std::ifstream fb(b, std::ios::binary);

  std::vector<char> ba(4096), bb(4096);
  while (fa && fb) {
    fa.read(ba.data(), ba.size());
    fb.read(bb.data(), bb.size());

    if (fa.gcount() != fb.gcount()) return false;
    if (memcmp(ba.data(), bb.data(), fa.gcount()) != 0) return false;
  }
  return fa.eof() && fb.eof();
}

static std::string readAllString(const fs::path& p) {
  std::ifstream in(p, std::ios::binary);
  std::stringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

static void writeString(const fs::path& p, const std::string& s) {
  std::ofstream out(p, std::ios::binary);
  out << s;
}

static std::vector<uint8_t> readAllBytes(const fs::path& p) {
  std::ifstream in(p, std::ios::binary);
  std::vector<uint8_t> data;
  char c;
  while (in.get(c)) data.push_back((uint8_t)c);
  return data;
}

static void writeBytes(const fs::path& p, const std::vector<uint8_t>& data) {
  std::ofstream out(p, std::ios::binary);
  for (auto b : data) out.put((char)b);
}

// -----------------------------------------------------------------------------
// 1. Тест: k=8, один байт
// -----------------------------------------------------------------------------
TEST(HammingFileCoding, SingleByte_k8) {
  HammingEncoder enc(8);  // стандарт k=8 → (12,8)

  fs::path orig = fs::temp_directory_path() / "orig1.bin";
  fs::path encf = fs::temp_directory_path() / "enc1.bin";
  fs::path decf = fs::temp_directory_path() / "dec1.bin";

  // 1 байт
  {
    std::ofstream f(orig, std::ios::binary);
    f.put(0b10101010);
  }

  size_t lastBits = 0;

  {
    std::ifstream in(orig, std::ios::binary);
    std::ofstream out(encf, std::ios::binary);
    ASSERT_TRUE(in.is_open());
    ASSERT_TRUE(out.is_open());
    enc.encodeFile(in, out, lastBits);
  }

  EXPECT_EQ(lastBits, 0);

  {
    std::ifstream in(encf, std::ios::binary);
    std::ofstream out(decf, std::ios::binary);
    ASSERT_TRUE(in.is_open());
    ASSERT_TRUE(out.is_open());
    auto [success, errors] = enc.decodeFile(in, out, lastBits);
    ASSERT_TRUE(success);
  }

  EXPECT_TRUE(filesEqual(orig, decf));
}

// -----------------------------------------------------------------------------
// 2. k=8, несколько байтов
// -----------------------------------------------------------------------------
TEST(HammingFileCoding, MultiByte_k8) {
  HammingEncoder enc(8);

  fs::path orig = fs::temp_directory_path() / "orig2.bin";
  fs::path encf = fs::temp_directory_path() / "enc2.bin";
  fs::path decf = fs::temp_directory_path() / "dec2.bin";

  // 100 байтов данных
  {
    std::ofstream f(orig, std::ios::binary);
    for (int i = 0; i < 100; i++) {
      f.put((char)i);
    }
  }

  size_t lastBits = 0;

  {
    std::ifstream in(orig, std::ios::binary);
    std::ofstream out(encf, std::ios::binary);
    enc.encodeFile(in, out, lastBits);
  }

  EXPECT_EQ(lastBits, 0);

  {
    std::ifstream in(encf, std::ios::binary);
    std::ofstream out(decf, std::ios::binary);
    auto [success, errors] = enc.decodeFile(in, out, lastBits);
    ASSERT_TRUE(success);
  }

  EXPECT_TRUE(filesEqual(orig, decf));
}

// -----------------------------------------------------------------------------
// 3. Неполный блок: k=13, всего 8 бит входных
// -----------------------------------------------------------------------------
TEST(HammingFileCoding, PartialBlock_k13) {
  HammingEncoder enc(13);  // k=13 → codeword n = 13 + r = 17..20

  fs::path orig = fs::temp_directory_path() / "orig3.bin";
  fs::path encf = fs::temp_directory_path() / "enc3.bin";
  fs::path decf = fs::temp_directory_path() / "dec3.bin";

  // записываем один байт (8 бит)
  {
    std::ofstream f(orig, std::ios::binary);
    f.put(0b11001100);
  }

  size_t lastBits = 0;

  {
    std::ifstream in(orig, std::ios::binary);
    std::ofstream out(encf, std::ios::binary);
    enc.encodeFile(in, out, lastBits);
  }

  EXPECT_EQ(lastBits, 8);

  {
    std::ifstream in(encf, std::ios::binary);
    std::ofstream out(decf, std::ios::binary);
    auto [success, errors] = enc.decodeFile(in, out, lastBits);
    ASSERT_TRUE(success);
  }

  EXPECT_TRUE(filesEqual(orig, decf));
}

// -----------------------------------------------------------------------------
// 4. Случайные данные (k=8)
// -----------------------------------------------------------------------------
TEST(HammingFileCoding, RandomData) {
  HammingEncoder enc(8);

  fs::path orig = fs::temp_directory_path() / "orig4.bin";
  fs::path encf = fs::temp_directory_path() / "enc4.bin";
  fs::path decf = fs::temp_directory_path() / "dec4.bin";

  std::mt19937 gen(123);
  std::uniform_int_distribution<int> d(0, 255);

  {
    std::ofstream f(orig, std::ios::binary);
    for (int i = 0; i < 5000; i++) f.put((char)d(gen));
  }

  size_t lastBits = 0;
  {
    std::ifstream in(orig, std::ios::binary);
    std::ofstream out(encf, std::ios::binary);
    enc.encodeFile(in, out, lastBits);
  }
  EXPECT_EQ(lastBits, 0);

  {
    std::ifstream in(encf, std::ios::binary);
    std::ofstream out(decf, std::ios::binary);
    auto [success, errors] = enc.decodeFile(in, out, lastBits);
    ASSERT_TRUE(success);
  }

  EXPECT_TRUE(filesEqual(orig, decf));
}

// -----------------------------------------------------------------------------
// 5. Однобитная ошибка — должна исправляться
// -----------------------------------------------------------------------------
TEST(HammingFileCoding, SingleBitErrorCorrects) {
  HammingEncoder enc(8);

  fs::path orig = fs::temp_directory_path() / "orig5.bin";
  fs::path encf = fs::temp_directory_path() / "enc5.bin";
  fs::path decf = fs::temp_directory_path() / "dec5.bin";

  {
    std::ofstream f(orig, std::ios::binary);
    f << "HELLO WORLD!";
  }

  size_t lastBits = 0;
  {
    std::ifstream in(orig, std::ios::binary);
    std::ofstream out(encf, std::ios::binary);
    enc.encodeFile(in, out, lastBits);
  }

  // вносим 1-битную ошибку
  {
    std::fstream f(encf, std::ios::in | std::ios::out | std::ios::binary);
    f.seekp(10);  // произвольный байт
    char c;
    f.get(c);
    c ^= 0x01;  // flip 1 bit
    f.seekp(10);
    f.put(c);
  }

  {
    std::ifstream in(encf, std::ios::binary);
    std::ofstream out(decf, std::ios::binary);
    auto [success, errors] = enc.decodeFile(in, out, lastBits);
    ASSERT_TRUE(success);
    EXPECT_GT(errors, 0);  // должна быть исправлена хотя бы одна ошибка
  }

  EXPECT_TRUE(filesEqual(orig, decf));
}

// -----------------------------------------------------------------------------
// 6. Байтовое сравнение
// -----------------------------------------------------------------------------
TEST(HammingFileCoding, ByteWiseCheck) {
  std::vector<uint8_t> original = {0xAB, 0x00, 0x7F};

  fs::path tempDir = fs::temp_directory_path() / "ham_test_bytes";
  fs::create_directories(tempDir);

  fs::path fileIn = tempDir / "input.bin";
  fs::path fileEnc = tempDir / "encoded.bin";
  fs::path fileOut = tempDir / "output.bin";

  writeBytes(fileIn, original);

  hamarc::HammingEncoder enc(8, true);

  size_t lastBits = 0;
  {
    std::ifstream in(fileIn, std::ios::binary);
    std::ofstream out(fileEnc, std::ios::binary);
    ASSERT_TRUE(enc.encodeFile(in, out, lastBits));
  }

  {
    std::ifstream in(fileEnc, std::ios::binary);
    std::ofstream out(fileOut, std::ios::binary);
    auto [success, errors] = enc.decodeFile(in, out, lastBits);
    ASSERT_TRUE(success);
  }

  std::vector<uint8_t> result = readAllBytes(fileOut);
  ASSERT_EQ(result.size(), original.size());

  for (size_t i = 0; i < original.size(); i++) {
    EXPECT_EQ(result[i], original[i]) << "Ошибка в байте #" << i;
  }
}

// -----------------------------------------------------------------------------
// 7. Текстовый файл
// -----------------------------------------------------------------------------
TEST(HammingFileCoding, TextFileCheck) {
  std::string text =
      "Hello, Hamming!\n"
      "This is a test.\n"
      "1234567890\n";

  fs::path tempDir = fs::temp_directory_path() / "ham_test_text";
  fs::create_directories(tempDir);

  fs::path fileIn = tempDir / "input.txt";
  fs::path fileEnc = tempDir / "encoded.bin";
  fs::path fileOut = tempDir / "output.txt";

  writeString(fileIn, text);

  hamarc::HammingEncoder enc(8, true);

  size_t lastBits = 0;
  {
    std::ifstream in(fileIn, std::ios::binary);
    std::ofstream out(fileEnc, std::ios::binary);
    ASSERT_TRUE(enc.encodeFile(in, out, lastBits));
  }

  {
    std::ifstream in(fileEnc, std::ios::binary);
    std::ofstream out(fileOut, std::ios::binary);
    auto [success, errors] = enc.decodeFile(in, out, lastBits);
    ASSERT_TRUE(success);
  }

  std::string decoded = readAllString(fileOut);
  ASSERT_EQ(decoded.size(), text.size());

  for (size_t i = 0; i < text.size(); i++) {
    EXPECT_EQ(decoded[i], text[i]) << "Mismatch at char #" << i;
  }
}

// -----------------------------------------------------------------------------
// 8. Различные размеры блоков
// -----------------------------------------------------------------------------
TEST(HammingFileCoding, TextFileCheckVariableBlockSizes) {
  std::string text =
      "Hello, My dear!\n"
      "This is a test file.\n"
      "I want sleep. Archivator is difficult.\n"
      "1234567890\n";

  std::vector<int> blockSizes = {5, 8, 11, 13, 16};

  for (int k : blockSizes) {
    fs::path tempDir =
        fs::temp_directory_path() / ("ham_test_text_k" + std::to_string(k));
    fs::create_directories(tempDir);

    fs::path fileIn = tempDir / "input.txt";
    fs::path fileEnc = tempDir / "encoded.bin";
    fs::path fileOut = tempDir / "output.txt";

    writeString(fileIn, text);

    hamarc::HammingEncoder enc((uint8_t)k, true);

    size_t lastBits = 0;
    {
      std::ifstream in(fileIn, std::ios::binary);
      std::ofstream out(fileEnc, std::ios::binary);
      ASSERT_TRUE(enc.encodeFile(in, out, lastBits));
    }

    {
      std::ifstream in(fileEnc, std::ios::binary);
      std::ofstream out(fileOut, std::ios::binary);
      auto [success, errors] = enc.decodeFile(in, out, lastBits);
      ASSERT_TRUE(success);
    }

    std::string decoded = readAllString(fileOut);
    ASSERT_EQ(decoded.size(), text.size());

    for (size_t i = 0; i < text.size(); i++) {
      EXPECT_EQ(decoded[i], text[i])
          << "Mismatch at char #" << i << " при k=" << k;
    }
  }
}