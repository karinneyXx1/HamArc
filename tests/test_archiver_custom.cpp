#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <ios>
#include <iterator>
#include <string>
#include <vector>

#include "archive.h"

namespace hamarc {
namespace {

class ArchiveTest : public ::testing::Test {
 protected:
  void SetUp() override {
    CreateTestFile("test1.txt", "Hello, World!");
    CreateTestFile("test2.bin", std::string(100, 'A'));
    CreateTestFile("empty.txt", "");
    CreateTestFile("large_file.bin", std::string(10000, 'X'));
  }

  void TearDown() override {
    std::remove("test1.txt");
    std::remove("test2.bin");
    std::remove("empty.txt");
    std::remove("large_file.bin");
    std::remove("test_archive.haf");
    std::remove("test_archive2.haf");
    std::remove("combined.haf");
    std::remove("extracted_test1.txt");
    std::remove("extracted_test2.bin");
    std::remove("extracted_empty.txt");
  }

  void CreateTestFile(const std::string& filename, const std::string& content) {
    std::ofstream file(filename, std::ios::binary);
    file.write(content.c_str(), content.size());
    file.close();
  }

  bool FilesEqual(const std::string& file1, const std::string& file2) {
    std::ifstream f1(file1, std::ios::binary);
    std::ifstream f2(file2, std::ios::binary);

    if (!f1.is_open() || !f2.is_open()) return false;

    return std::equal(std::istreambuf_iterator<char>(f1),
                      std::istreambuf_iterator<char>(),
                      std::istreambuf_iterator<char>(f2));
  }
};

TEST_F(ArchiveTest, CreateArchiveWithSingleFile) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError result = archive.Create(files, 8, true);
  EXPECT_EQ(result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, CreateArchiveWithMultipleFiles) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin"};
  ArchiveError result = archive.Create(files, 8, true);
  EXPECT_EQ(result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, CreateArchiveWithEmptyFile) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"empty.txt"};
  ArchiveError result = archive.Create(files, 8, true);
  EXPECT_EQ(result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, CreateArchiveNoInputFiles) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files;
  ArchiveError result = archive.Create(files, 8, true);
  EXPECT_EQ(result, ArchiveError::kNoInputFiles);
}

TEST_F(ArchiveTest, CreateArchiveWithDifferentDataBits) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError result1 = archive.Create(files, 4, true);
  EXPECT_EQ(result1, ArchiveError::kSuccess);
  ArchiveError result2 = archive.Create(files, 8, true);
  EXPECT_EQ(result2, ArchiveError::kSuccess);
  ArchiveError result3 = archive.Create(files, 16, true);
  EXPECT_EQ(result3, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, ListArchiveContents) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);
  ArchiveError list_result = archive.List();
  EXPECT_EQ(list_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, ListNonExistentArchive) {
  Archive archive("nonexistent.haf");
  ArchiveError result = archive.List();
  EXPECT_EQ(result, ArchiveError::kArchiveNotFound);
}

TEST_F(ArchiveTest, ExtractMultipleFiles) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  ArchiveError extract_result = archive.Extract(files);
  EXPECT_EQ(extract_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, ExtractAllFiles) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  ArchiveError extract_result = archive.Extract();
  EXPECT_EQ(extract_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, ExtractNonExistentFile) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  std::vector<std::string> extract_files = {"nonexistent.txt"};
  ArchiveError extract_result = archive.Extract(extract_files);
  EXPECT_EQ(extract_result, ArchiveError::kFileNotFound);
}

TEST_F(ArchiveTest, ExtractFromNonExistentArchive) {
  Archive archive("nonexistent.haf");
  ArchiveError result = archive.Extract();
  EXPECT_EQ(result, ArchiveError::kArchiveNotFound);
}

TEST_F(ArchiveTest, AppendSingleFile) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  std::vector<std::string> append_files = {"test2.bin"};
  ArchiveError append_result = archive.Append(append_files);
  EXPECT_EQ(append_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, AppendMultipleFiles) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  std::vector<std::string> append_files = {"test2.bin", "empty.txt"};
  ArchiveError append_result = archive.Append(append_files);
  EXPECT_EQ(append_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, AppendToNonExistentArchive) {
  Archive archive("nonexistent.haf");
  std::vector<std::string> append_files = {"test1.txt"};
  ArchiveError result = archive.Append(append_files);
  EXPECT_EQ(result, ArchiveError::kArchiveNotFound);
}

TEST_F(ArchiveTest, AppendNoFiles) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  std::vector<std::string> append_files;
  ArchiveError append_result = archive.Append(append_files);
  EXPECT_EQ(append_result, ArchiveError::kNoInputFiles);
}

TEST_F(ArchiveTest, DeleteSingleFile) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  std::vector<std::string> delete_files = {"test1.txt"};
  ArchiveError delete_result = archive.DeleteFiles(delete_files);
  EXPECT_EQ(delete_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, DeleteMultipleFiles) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin", "empty.txt"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  std::vector<std::string> delete_files = {"test1.txt", "empty.txt"};
  ArchiveError delete_result = archive.DeleteFiles(delete_files);
  EXPECT_EQ(delete_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, DeleteNonExistentFile) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  std::vector<std::string> delete_files = {"nonexistent.txt"};
  ArchiveError delete_result = archive.DeleteFiles(delete_files);
  EXPECT_EQ(delete_result, ArchiveError::kFileNotFound);
}

TEST_F(ArchiveTest, DeleteFromNonExistentArchive) {
  Archive archive("nonexistent.haf");
  std::vector<std::string> delete_files = {"test1.txt"};
  ArchiveError result = archive.DeleteFiles(delete_files);
  EXPECT_EQ(result, ArchiveError::kArchiveNotFound);
}

TEST_F(ArchiveTest, DeleteNoFiles) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  std::vector<std::string> delete_files;
  ArchiveError delete_result = archive.DeleteFiles(delete_files);
  EXPECT_EQ(delete_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, ConcatenateArchives) {
  Archive archive1("test_archive.haf");
  std::vector<std::string> files1 = {"test1.txt"};
  ArchiveError create_result1 = archive1.Create(files1, 8, true);
  ASSERT_EQ(create_result1, ArchiveError::kSuccess);

  Archive archive2("test_archive2.haf");
  std::vector<std::string> files2 = {"test2.bin"};
  ArchiveError create_result2 = archive2.Create(files2, 8, true);
  ASSERT_EQ(create_result2, ArchiveError::kSuccess);

  ArchiveError concat_result =
      archive1.Concatenate("test_archive2.haf", "combined.haf");
  EXPECT_EQ(concat_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, ConcatenateWithDifferentDataBits) {
  Archive archive1("test_archive.haf");
  std::vector<std::string> files1 = {"test1.txt"};
  ArchiveError create_result1 = archive1.Create(files1, 4, true);
  ASSERT_EQ(create_result1, ArchiveError::kSuccess);

  Archive archive2("test_archive2.haf");
  std::vector<std::string> files2 = {"test2.bin"};
  ArchiveError create_result2 = archive2.Create(files2, 8, true);
  ASSERT_EQ(create_result2, ArchiveError::kSuccess);

  ArchiveError concat_result =
      archive1.Concatenate("test_archive2.haf", "combined.haf");
  EXPECT_EQ(concat_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, ConcatenateNonExistentArchive) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  ArchiveError concat_result =
      archive.Concatenate("nonexistent.haf", "combined.haf");
  EXPECT_EQ(concat_result, ArchiveError::kArchiveNotFound);
}

TEST_F(ArchiveTest, CheckArchiveIntegrity) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  Archive::RecoveryStats stats;
  ArchiveError check_result = archive.CheckArchive(&stats);
  EXPECT_EQ(check_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, CheckNonExistentArchive) {
  Archive archive("nonexistent.haf");
  Archive::RecoveryStats stats;
  ArchiveError result = archive.CheckArchive(&stats);
  EXPECT_EQ(result, ArchiveError::kArchiveNotFound);
}

TEST_F(ArchiveTest, ExtractWithErrorRecovery) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  Archive::RecoveryStats stats;
  ArchiveError extract_result = archive.Extract(files, true, &stats);
  EXPECT_EQ(extract_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, CreateWithNoGlobalParity) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError result = archive.Create(files, 8, false);
  EXPECT_EQ(result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, CreateWithLargeFile) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"large_file.bin"};
  ArchiveError result = archive.Create(files, 8, true);
  EXPECT_EQ(result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, AppendAndExtract) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  std::vector<std::string> append_files = {"test2.bin"};
  ArchiveError append_result = archive.Append(append_files);
  ASSERT_EQ(append_result, ArchiveError::kSuccess);

  ArchiveError extract_result = archive.Extract();
  EXPECT_EQ(extract_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, DeleteAndList) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  std::vector<std::string> delete_files = {"test1.txt"};
  ArchiveError delete_result = archive.DeleteFiles(delete_files);
  ASSERT_EQ(delete_result, ArchiveError::kSuccess);

  ArchiveError list_result = archive.List();
  EXPECT_EQ(list_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, CreateWithDataBits2) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError result = archive.Create(files, 2, true);
  EXPECT_EQ(result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, CreateWithDataBits32) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError result = archive.Create(files, 32, true);
  EXPECT_EQ(result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, ExtractEmptyFile) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"empty.txt"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  ArchiveError extract_result = archive.Extract(files);
  EXPECT_EQ(extract_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, MultipleOperationsOnSameArchive) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  std::vector<std::string> append_files = {"test2.bin"};
  ArchiveError append_result = archive.Append(append_files);
  ASSERT_EQ(append_result, ArchiveError::kSuccess);

  ArchiveError list_result = archive.List();
  ASSERT_EQ(list_result, ArchiveError::kSuccess);

  ArchiveError extract_result = archive.Extract();
  EXPECT_EQ(extract_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, CreateArchiveWithSpecialCharacters) {
  CreateTestFile("file with spaces.txt", "content");
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"file with spaces.txt"};
  ArchiveError result = archive.Create(files, 8, true);
  EXPECT_EQ(result, ArchiveError::kSuccess);
  std::remove("file with spaces.txt");
}

TEST_F(ArchiveTest, CheckArchiveAfterModifications) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  std::vector<std::string> append_files = {"empty.txt"};
  ArchiveError append_result = archive.Append(append_files);
  ASSERT_EQ(append_result, ArchiveError::kSuccess);

  Archive::RecoveryStats stats;
  ArchiveError check_result = archive.CheckArchive(&stats);
  EXPECT_EQ(check_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, LargeNumberOfFiles) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files;
  for (int i = 0; i < 10; ++i) {
    std::string filename = "test" + std::to_string(i) + ".txt";
    CreateTestFile(filename, "content" + std::to_string(i));
    files.push_back(filename);
  }

  ArchiveError create_result = archive.Create(files, 8, true);
  EXPECT_EQ(create_result, ArchiveError::kSuccess);

  for (int i = 0; i < 10; ++i) {
    std::string filename = "test" + std::to_string(i) + ".txt";
    std::remove(filename.c_str());
  }
}

TEST_F(ArchiveTest, ConcatenateAndExtract) {
  Archive archive1("test_archive.haf");
  std::vector<std::string> files1 = {"test1.txt"};
  ArchiveError create_result1 = archive1.Create(files1, 8, true);
  ASSERT_EQ(create_result1, ArchiveError::kSuccess);

  Archive archive2("test_archive2.haf");
  std::vector<std::string> files2 = {"test2.bin"};
  ArchiveError create_result2 = archive2.Create(files2, 8, true);
  ASSERT_EQ(create_result2, ArchiveError::kSuccess);

  ArchiveError concat_result =
      archive1.Concatenate("test_archive2.haf", "combined.haf");
  ASSERT_EQ(concat_result, ArchiveError::kSuccess);

  Archive combined_archive("combined.haf");
  ArchiveError extract_result = combined_archive.Extract();
  EXPECT_EQ(extract_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, DeleteAllFiles) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  ArchiveError delete_result = archive.DeleteFiles(files);
  EXPECT_EQ(delete_result, ArchiveError::kSuccess);
}

TEST_F(ArchiveTest, VerifyArchiveStructure) {
  Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};
  ArchiveError create_result = archive.Create(files, 8, true);
  ASSERT_EQ(create_result, ArchiveError::kSuccess);

  std::ifstream archive_file("test_archive.haf", std::ios::binary);
  EXPECT_TRUE(archive_file.is_open());

  uint32_t version;
  size_t file_count;
  uint8_t data_bits;
  bool use_global_parity;

  archive_file.read(reinterpret_cast<char*>(&version), sizeof(version));
  archive_file.read(reinterpret_cast<char*>(&file_count), sizeof(file_count));
  archive_file.read(reinterpret_cast<char*>(&data_bits), sizeof(data_bits));
  archive_file.read(reinterpret_cast<char*>(&use_global_parity),
                    sizeof(use_global_parity));

  EXPECT_EQ(version, 1);
  EXPECT_EQ(file_count, 1);
  EXPECT_EQ(data_bits, 8);
  EXPECT_EQ(use_global_parity, true);
}

}  // namespace
}  // namespace hamarc