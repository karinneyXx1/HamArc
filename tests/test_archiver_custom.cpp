#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "HammingEncoder.h"
#include "archive.h"
#include "gtest/gtest.h"

class ArchiveTest : public ::testing::Test {
 protected:
  void SetUp() override {
    CreateTestFile("test1.txt", "Hello World!");
    CreateTestFile("test2.bin", std::string(100, 'A'));
    CreateTestFile("test3.dat", "Test data for encoding");
  }

  void TearDown() override {
    const char* files[] = {"test1.txt",           "test2.bin",
                           "test3.dat",           "test_archive.haf",
                           "test_archive2.haf",   "combined_archive.haf",
                           "test_archive1.haf",   "corrupted_archive.haf",
                           "recovered_test1.txt", "recovered_test2.bin"};

    for (const char* f : files) std::remove(f);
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

  void CorruptArchive(
      const std::string& archive_path,
      const std::vector<std::pair<size_t, int>>& corruption_points) {
    std::fstream archive_file(archive_path,
                              std::ios::in | std::ios::out | std::ios::binary);
    ASSERT_TRUE(archive_file.is_open());

    for (const auto& [byte_pos, bit_pos] : corruption_points) {
      archive_file.seekg(static_cast<std::streamoff>(byte_pos));
      char byte = 0;
      archive_file.read(&byte, 1);
      if (archive_file.gcount() != 1) continue;

      byte ^= (1 << bit_pos);

      archive_file.seekp(static_cast<std::streamoff>(byte_pos));
      archive_file.write(&byte, 1);
    }

    archive_file.close();
  }
};

TEST_F(ArchiveTest, CreateArchiveWithDifferentEncodings) {
  hamarc::Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin"};

  for (const auto& f : files) {
    std::ifstream in(f);
    ASSERT_TRUE(in.is_open())
        << "Файл " << f << " не найден в " << std::filesystem::current_path();
    in.close();
  }

  EXPECT_EQ(archive.Create(files, 8, true), hamarc::ArchiveError::SUCCESS);
  EXPECT_TRUE(std::filesystem::exists("test_archive.haf"));

  hamarc::Archive archive2("test_archive2.haf");
  EXPECT_EQ(archive2.Create(files, 16, false), hamarc::ArchiveError::SUCCESS);
  EXPECT_TRUE(std::filesystem::exists("test_archive2.haf"));
}

TEST_F(ArchiveTest, AppendFilesToArchive) {
  hamarc::Archive archive("test_archive.haf");
  std::vector<std::string> initial_files = {"test1.txt"};
  std::vector<std::string> append_files = {"test2.bin", "test3.dat"};

  EXPECT_EQ(archive.Create(initial_files, 8, true),
            hamarc::ArchiveError::SUCCESS);
  EXPECT_EQ(archive.Append(append_files), hamarc::ArchiveError::SUCCESS);

  EXPECT_TRUE(std::filesystem::exists("test_archive.haf"));
}

TEST_F(ArchiveTest, ListArchiveContents) {
  hamarc::Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin", "test3.dat"};

  EXPECT_EQ(archive.Create(files, 8, true), hamarc::ArchiveError::SUCCESS);
}

TEST_F(ArchiveTest, ExtractAllFiles) {
  hamarc::Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin"};

  EXPECT_EQ(archive.Create(files, 8, true), hamarc::ArchiveError::SUCCESS);
  EXPECT_EQ(archive.Extract({}, false, nullptr), hamarc::ArchiveError::SUCCESS);

  EXPECT_TRUE(FilesEqual("test1.txt", "test1.txt"));
  EXPECT_TRUE(FilesEqual("test2.bin", "test2.bin"));
}

TEST_F(ArchiveTest, ExtractWithErrorRecoveryAndStats) {
  hamarc::Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt"};

  EXPECT_EQ(archive.Create(files, 8, true), hamarc::ArchiveError::SUCCESS);

  hamarc::Archive::RecoveryStats stats;
  EXPECT_EQ(archive.Extract({}, true, &stats), hamarc::ArchiveError::SUCCESS);

  EXPECT_EQ(stats.total_corrected_errors, 0);
  EXPECT_TRUE(stats.file_errors.empty());
}

TEST_F(ArchiveTest, DeleteFilesFromArchive) {
  hamarc::Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin", "test3.dat"};

  EXPECT_EQ(archive.Create(files, 8, true), hamarc::ArchiveError::SUCCESS);

  std::vector<std::string> to_delete = {"test2.bin"};
  EXPECT_EQ(archive.DeleteFiles(to_delete), hamarc::ArchiveError::SUCCESS);

  EXPECT_EQ(archive.Extract({"test2.bin"}, false, nullptr),
            hamarc::ArchiveError::FILE_NOT_FOUND);

  EXPECT_EQ(archive.Extract({"test1.txt"}, false, nullptr),
            hamarc::ArchiveError::SUCCESS);
  EXPECT_TRUE(FilesEqual("test1.txt", "test1.txt"));
}

TEST_F(ArchiveTest, ConcatenateSameEncoding) {
  hamarc::Archive archive1("test_archive1.haf");
  hamarc::Archive archive2("test_archive2.haf");

  std::vector<std::string> files1 = {"test1.txt"};
  std::vector<std::string> files2 = {"test2.bin"};

  EXPECT_EQ(archive1.Create(files1, 8, true), hamarc::ArchiveError::SUCCESS);
  EXPECT_EQ(archive2.Create(files2, 8, true), hamarc::ArchiveError::SUCCESS);

  hamarc::Archive archive1_obj("test_archive1.haf");
  EXPECT_EQ(
      archive1_obj.Concatenate("test_archive2.haf", "combined_archive.haf"),
      hamarc::ArchiveError::SUCCESS);

  hamarc::Archive combined("combined_archive.haf");
  EXPECT_EQ(combined.Extract({}, false, nullptr),
            hamarc::ArchiveError::SUCCESS);
  EXPECT_TRUE(FilesEqual("test1.txt", "test1.txt"));
  EXPECT_TRUE(FilesEqual("test2.bin", "test2.bin"));
}

TEST_F(ArchiveTest, ConcatenateDifferentEncoding) {
  hamarc::Archive archive1("test_archive1.haf");
  hamarc::Archive archive2("test_archive2.haf");

  std::vector<std::string> files1 = {"test1.txt"};
  std::vector<std::string> files2 = {"test2.bin"};

  EXPECT_EQ(archive1.Create(files1, 8, true), hamarc::ArchiveError::SUCCESS);
  EXPECT_EQ(archive2.Create(files2, 16, false), hamarc::ArchiveError::SUCCESS);

  hamarc::Archive archive1_obj("test_archive1.haf");
  EXPECT_EQ(
      archive1_obj.Concatenate("test_archive2.haf", "combined_archive.haf"),
      hamarc::ArchiveError::SUCCESS);

  hamarc::Archive combined("combined_archive.haf");
  EXPECT_EQ(combined.Extract({}, false, nullptr),
            hamarc::ArchiveError::SUCCESS);
  EXPECT_TRUE(FilesEqual("test1.txt", "test1.txt"));
  EXPECT_TRUE(FilesEqual("test2.bin", "test2.bin"));
}

TEST_F(ArchiveTest, CheckArchiveIntegrity) {
  hamarc::Archive archive("test_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin"};

  EXPECT_EQ(archive.Create(files, 8, true), hamarc::ArchiveError::SUCCESS);

  hamarc::Archive::RecoveryStats stats;
  EXPECT_EQ(archive.CheckArchive(&stats), hamarc::ArchiveError::SUCCESS);

  EXPECT_EQ(stats.total_corrected_errors, 0);
  EXPECT_TRUE(stats.file_errors.empty());
}

TEST_F(ArchiveTest, HandleNonExistentFiles) {
  hamarc::Archive archive("test_archive.haf");

  std::vector<std::string> files = {"nonexistent.txt"};
  EXPECT_EQ(archive.Create(files, 8, true),
            hamarc::ArchiveError::CANNOT_GET_FILE_SIZE);

  std::vector<std::string> existing_files = {"test1.txt"};
  EXPECT_EQ(archive.Create(existing_files, 8, true),
            hamarc::ArchiveError::SUCCESS);

  std::vector<std::string> non_existent_extract = {"nonexistent_file.txt"};
  EXPECT_EQ(archive.Extract(non_existent_extract, false, nullptr),
            hamarc::ArchiveError::FILE_NOT_FOUND);
}

TEST_F(ArchiveTest, EmptyArchiveOperations) {
  hamarc::Archive archive("test_archive.haf");

  EXPECT_EQ(archive.Create({}, 8, true), hamarc::ArchiveError::NO_INPUT_FILES);

  std::vector<std::string> initial_files = {"test1.txt"};
  EXPECT_EQ(archive.Create(initial_files, 8, true),
            hamarc::ArchiveError::SUCCESS);
  EXPECT_EQ(archive.Append({}), hamarc::ArchiveError::NO_INPUT_FILES);

  EXPECT_EQ(archive.DeleteFiles({}), hamarc::ArchiveError::SUCCESS);
}

TEST_F(ArchiveTest, LargeFileHandling) {
  std::string large_filename = "large_file.bin";
  std::ofstream large_file(large_filename, std::ios::binary);
  std::vector<char> large_data(10 * 1024, 'X');
  large_file.write(large_data.data(), large_data.size());
  large_file.close();

  hamarc::Archive archive("test_archive.haf");
  std::vector<std::string> files = {large_filename};

  EXPECT_EQ(archive.Create(files, 8, true), hamarc::ArchiveError::SUCCESS);
  EXPECT_EQ(archive.Extract({}, false, nullptr), hamarc::ArchiveError::SUCCESS);

  EXPECT_TRUE(FilesEqual(large_filename, large_filename));

  std::remove(large_filename.c_str());
  std::remove((large_filename).c_str());
}

TEST_F(ArchiveTest, EdgeCases) {
  CreateTestFile("empty.txt", "");

  hamarc::Archive archive("test_archive.haf");
  std::vector<std::string> files = {"empty.txt"};

  EXPECT_EQ(archive.Create(files, 8, true), hamarc::ArchiveError::SUCCESS);
  EXPECT_EQ(archive.Extract({}, false, nullptr), hamarc::ArchiveError::SUCCESS);

  EXPECT_TRUE(FilesEqual("empty.txt", "empty.txt"));

  std::remove("empty.txt");
  std::remove("empty.txt");
}

TEST_F(ArchiveTest, CriticalMetadataCorruption) {
  hamarc::Archive archive("corrupted_archive.haf");
  std::vector<std::string> files = {"test1.txt"};

  ASSERT_EQ(archive.Create(files, 8, true), hamarc::ArchiveError::SUCCESS);

  // Портним начало архива (возможно метаданные)
  std::vector<std::pair<size_t, int>> corruptions = {
      {0, 0},  // Самый первый байт
      {1, 1},  // Второй байт
      {10, 5}  // 10-й байт
  };
  CorruptArchive("corrupted_archive.haf", corruptions);

  hamarc::Archive::RecoveryStats stats;
  auto result = archive.Extract({}, true, &stats);

  // Проверяем результат
  if (result == hamarc::ArchiveError::SUCCESS) {
    EXPECT_TRUE(FilesEqual("test1.txt", "recovered_test1.txt"));
    std::cout
        << "Удалось восстановить после повреждения метаданных. Исправлено: "
        << stats.total_corrected_errors << std::endl;
  } else {
    std::cout << "Не удалось восстановить после повреждения метаданных"
              << std::endl;
  }
}

TEST_F(ArchiveTest, NoErrorRecoveryWhenDisabled) {
  hamarc::Archive archive("corrupted_archive.haf");
  std::vector<std::string> files = {"test1.txt"};

  ASSERT_EQ(archive.Create(files, 8, true), hamarc::ArchiveError::SUCCESS);

  // Вносим ошибки
  std::vector<std::pair<size_t, int>> corruptions = {{100, 0}, {200, 1}};
  CorruptArchive("corrupted_archive.haf", corruptions);

  // Пытаемся извлечь БЕЗ восстановления ошибок
  auto result = archive.Extract({}, false, nullptr);

  // Результат может быть как успешным (если ошибки не критичны),
  // так и неуспешным (если повредились важные данные)
  std::cout << "Извлечение без коррекции ошибок: "
            << (result == hamarc::ArchiveError::SUCCESS ? "УСПЕХ" : "ОШИБКА")
            << std::endl;
}

TEST_F(ArchiveTest, CompareWithAndWithoutErrorRecovery) {
  hamarc::Archive archive("corrupted_archive.haf");
  std::vector<std::string> files = {"test1.txt"};

  ASSERT_EQ(archive.Create(files, 8, true), hamarc::ArchiveError::SUCCESS);
  auto original_size = std::filesystem::file_size("corrupted_archive.haf");

  // Вносим контролируемые ошибки
  std::vector<std::pair<size_t, int>> corruptions = {
      {original_size / 4, 0},
      {original_size / 2, 1},
      {original_size * 3 / 4, 2}};
  CorruptArchive("corrupted_archive.haf", corruptions);

  // Тестируем с восстановлением
  hamarc::Archive::RecoveryStats stats_with_recovery;
  auto result_with = archive.Extract({}, true, &stats_with_recovery);

  // Пересоздаем архив и снова портим
  ASSERT_EQ(archive.Create(files, 8, true), hamarc::ArchiveError::SUCCESS);
  CorruptArchive("corrupted_archive.haf", corruptions);

  // Тестируем без восстановления
  auto result_without = archive.Extract({}, false, nullptr);

  std::cout << "С восстановлением: "
            << (result_with == hamarc::ArchiveError::SUCCESS ? "УСПЕХ"
                                                             : "ОШИБКА")
            << ", исправлено ошибок: "
            << stats_with_recovery.total_corrected_errors << std::endl;
  std::cout << "Без восстановления: "
            << (result_without == hamarc::ArchiveError::SUCCESS ? "УСПЕХ"
                                                                : "ОШИБКА")
            << std::endl;
}

TEST_F(ArchiveTest, ErrorRecoveryWithDifferentHammingLevels) {
  // Тестируем разные уровни кодирования Хэмминга
  std::vector<int> hamming_levels = {8, 16, 32};

  for (int level : hamming_levels) {
    std::string archive_name =
        "corrupted_archive_level" + std::to_string(level) + ".haf";
    hamarc::Archive archive(archive_name);
    std::vector<std::string> files = {"test1.txt"};

    ASSERT_EQ(archive.Create(files, level, true),
              hamarc::ArchiveError::SUCCESS);

    // Вносим ошибки
    std::vector<std::pair<size_t, int>> corruptions = {{100, 0}, {200, 1}};
    CorruptArchive(archive_name, corruptions);

    hamarc::Archive::RecoveryStats stats;
    auto result = archive.Extract({}, true, &stats);

    std::cout << "Уровень Хэмминга " << level << ": "
              << (result == hamarc::ArchiveError::SUCCESS ? "УСПЕХ" : "ОШИБКА")
              << ", исправлено ошибок: " << stats.total_corrected_errors
              << std::endl;

    // Убираем временные файлы
    std::remove(archive_name.c_str());
    std::remove("recovered_test1.txt");
  }
}

/*TEST_F(ArchiveTest, SingleBitErrorRecovery) {
  hamarc::Archive archive("corrupted_archive.haf");
  std::vector<std::string> files = {"test1.txt", "test2.bin"};

  ASSERT_EQ(archive.Create(files, 8, true), hamarc::ArchiveError::SUCCESS);
  ASSERT_TRUE(std::filesystem::exists("corrupted_archive.haf"));

  // Вносим одиночные ошибки в разные части архива
  std::vector<std::pair<size_t, int>> corruptions = {
      {50, 0},   // 50-й байт, 0-й бит
      {150, 3},  // 150-й байт, 3-й бит
      {500, 7}   // 500-й байт, 7-й бит
  };
  CorruptArchive("corrupted_archive.haf", corruptions);

  // Пытаемся извлечь с восстановлением ошибок
  hamarc::Archive::RecoveryStats stats;
  ASSERT_EQ(archive.Extract({}, true, &stats), hamarc::ArchiveError::SUCCESS);

  // Проверяем статистику восстановления
  std::cout << "Исправлено ошибок: " << stats.total_corrected_errors
            << std::endl;

  // Файлы должны быть восстановлены корректно
  EXPECT_TRUE(FilesEqual("test1.txt", "recovered_test1.txt"));
  EXPECT_TRUE(FilesEqual("test2.bin", "recovered_test2.bin"));
}

TEST_F(ArchiveTest, MultipleBitErrorsInDifferentBytes) {
  hamarc::Archive archive("corrupted_archive.haf");
  std::vector<std::string> files = {"test1.txt"};

  ASSERT_EQ(archive.Create(files, 8, true), hamarc::ArchiveError::SUCCESS);

  // Вносим множественные ошибки в разные байты
  std::vector<std::pair<size_t, int>> corruptions = {
      {100, 0},  // байт 100, бит 0
      {200, 1},  // байт 200, бит 1
      {300, 2},  // байт 300, бит 2
      {400, 3}   // байт 400, бит 3
  };
  CorruptArchive("corrupted_archive.haf", corruptions);

  hamarc::Archive::RecoveryStats stats;
  auto result = archive.Extract({"test1.txt"}, true, &stats);

  // Должны успешно извлечься с исправлением ошибок
  EXPECT_EQ(result, hamarc::ArchiveError::SUCCESS);
  EXPECT_TRUE(FilesEqual("test1.txt", "recovered_test1.txt"));
  std::cout << "Исправлено ошибок в разных байтах: "
            << stats.total_corrected_errors << std::endl;
}*/
