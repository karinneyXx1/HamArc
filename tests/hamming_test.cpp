#include <gtest/gtest.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "HammingEncoder.h"

namespace hamarc {

TEST(HammingEncoderTest, BasicEncodeDecode) {
  HammingEncoder encoder(4, true);

  std::vector<bool> data = {1, 0, 1, 1};
  auto encoded = encoder.Encode(data);

  EXPECT_EQ(encoded.size(), encoder.GetCodeBits());

  auto [decoded, success] = encoder.Decode(encoded);

  EXPECT_TRUE(success);
  EXPECT_EQ(decoded, data);
}

TEST(HammingEncoderTest, SingleErrorCorrection) {
  HammingEncoder encoder(4, true);

  std::vector<bool> data = {1, 0, 1, 0};
  auto encoded = encoder.Encode(data);

  std::vector<bool> corrupted = encoded;
  corrupted[2] = !corrupted[2];

  auto [decoded, success] = encoder.Decode(corrupted);

  EXPECT_TRUE(success);
  EXPECT_EQ(decoded, data);
}

TEST(HammingEncoderTest, DoubleErrorDetection) {
  HammingEncoder encoder(4, true);

  std::vector<bool> data = {1, 0, 1, 0};
  auto encoded = encoder.Encode(data);

  std::vector<bool> corrupted = encoded;
  corrupted[1] = !corrupted[1];
  corrupted[3] = !corrupted[3];

  auto [decoded, success] = encoder.Decode(corrupted);

  EXPECT_FALSE(success);
}

TEST(HammingEncoderTest, AllZeroData) {
  HammingEncoder encoder(4, true);

  std::vector<bool> data = {0, 0, 0, 0};
  auto encoded = encoder.Encode(data);

  auto [decoded, success] = encoder.Decode(encoded);

  EXPECT_TRUE(success);
  EXPECT_EQ(decoded, data);
}

TEST(HammingEncoderTest, AllOneData) {
  HammingEncoder encoder(4, true);

  std::vector<bool> data = {1, 1, 1, 1};
  auto encoded = encoder.Encode(data);

  auto [decoded, success] = encoder.Decode(encoded);

  EXPECT_TRUE(success);
  EXPECT_EQ(decoded, data);
}

TEST(HammingEncoderTest, DifferentSizes) {
  HammingEncoder encoder8(8, true);
  HammingEncoder encoder16(16, true);

  std::vector<bool> data8 = {1, 0, 1, 0, 1, 1, 0, 0};
  std::vector<bool> data16(16, true);

  auto encoded8 = encoder8.Encode(data8);
  auto encoded16 = encoder16.Encode(data16);

  auto [decoded8, success8] = encoder8.Decode(encoded8);
  auto [decoded16, success16] = encoder16.Decode(encoded16);

  EXPECT_TRUE(success8);
  EXPECT_TRUE(success16);
  EXPECT_EQ(decoded8, data8);
  EXPECT_EQ(decoded16, data16);
}

TEST(HammingEncoderTest, FileEncodingDecoding) {
  HammingEncoder encoder(8, true);

  std::string test_data = "Hello, Hamming!";

  std::ofstream out_input("test_input.bin", std::ios::binary);
  out_input.write(test_data.c_str(), test_data.size());
  out_input.close();

  std::ifstream in_input("test_input.bin", std::ios::binary);
  std::ofstream out_encoded("test_encoded.bin", std::ios::binary);
  size_t last_bits = 0;

  bool encode_success = encoder.EncodeFile(in_input, out_encoded, last_bits);
  in_input.close();
  out_encoded.close();

  EXPECT_TRUE(encode_success);

  std::ifstream in_encoded("test_encoded.bin", std::ios::binary);
  std::ofstream out_decoded("test_decoded.bin", std::ios::binary);

  auto [decode_success, corrected] =
      encoder.DecodeFile(in_encoded, out_decoded, last_bits);
  in_encoded.close();
  out_decoded.close();

  EXPECT_TRUE(decode_success);

  std::ifstream in_decoded("test_decoded.bin", std::ios::binary);
  std::stringstream buffer;
  buffer << in_decoded.rdbuf();
  in_decoded.close();

  EXPECT_EQ(buffer.str(), test_data);

  std::remove("test_input.bin");
  std::remove("test_encoded.bin");
  std::remove("test_decoded.bin");
}

TEST(HammingEncoderTest, FileWithErrors) {
  HammingEncoder encoder(8, true);

  std::string test_data = "Test data for error correction";

  std::ofstream out_input("test_input.bin", std::ios::binary);
  out_input.write(test_data.c_str(), test_data.size());
  out_input.close();

  std::ifstream in_input("test_input.bin", std::ios::binary);
  std::ofstream out_encoded("test_encoded.bin", std::ios::binary);
  size_t last_bits = 0;

  encoder.EncodeFile(in_input, out_encoded, last_bits);
  in_input.close();
  out_encoded.close();

  std::fstream encoded_file("test_encoded.bin",
                            std::ios::in | std::ios::out | std::ios::binary);
  encoded_file.seekp(10);
  char byte;
  encoded_file.read(&byte, 1);
  byte ^= 0x01;
  encoded_file.seekp(10);
  encoded_file.write(&byte, 1);
  encoded_file.close();

  std::ifstream in_encoded("test_encoded.bin", std::ios::binary);
  std::ofstream out_decoded("test_decoded.bin", std::ios::binary);

  auto [decode_success, corrected] =
      encoder.DecodeFile(in_encoded, out_decoded, last_bits);
  in_encoded.close();
  out_decoded.close();

  EXPECT_TRUE(decode_success);
  EXPECT_GT(corrected, 0);

  std::remove("test_input.bin");
  std::remove("test_encoded.bin");
  std::remove("test_decoded.bin");
}

TEST(HammingEncoderTest, WithoutGlobalParity) {
  HammingEncoder encoder(4, false);

  std::vector<bool> data = {1, 0, 1, 1};
  auto encoded = encoder.Encode(data);

  auto [decoded, success] = encoder.Decode(encoded);

  EXPECT_TRUE(success);
  EXPECT_EQ(decoded, data);
}

TEST(HammingEncoderTest, LargeDataBlock) {
  HammingEncoder encoder(32, true);

  std::vector<bool> data(32);
  for (int i = 0; i < 32; ++i) {
    data[i] = i % 2;
  }

  auto encoded = encoder.Encode(data);
  auto [decoded, success] = encoder.Decode(encoded);

  EXPECT_TRUE(success);
  EXPECT_EQ(decoded, data);
}

TEST(HammingEncoderTest, RandomData) {
  HammingEncoder encoder(8, true);
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<> dis(0, 1);

  for (int test = 0; test < 10; ++test) {
    std::vector<bool> data(8);
    for (int i = 0; i < 8; ++i) {
      data[i] = dis(gen);
    }

    auto encoded = encoder.Encode(data);
    auto [decoded, success] = encoder.Decode(encoded);

    EXPECT_TRUE(success);
    EXPECT_EQ(decoded, data);
  }
}

}  // namespace hamarc