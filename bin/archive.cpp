#include "archive.h"

#include <sys/stat.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "HammingEncoder.h"
#include "util.h"

namespace hamarc {
ArchiveError Archive::Create(const std::vector<std::string>& input_files,
                             uint8_t data_bits, bool use_global_parity) {
  if (input_files.empty()) {
    return ArchiveError::NO_INPUT_FILES;
  }

  current_data_bits_ = data_bits;
  current_use_global_parity_ = use_global_parity;

  std::string archive_file_path = archive_path_;
  if (archive_file_path.find(".haf") == std::string::npos) {
    archive_file_path += ".haf";
  }
  std::ofstream archive_file(archive_file_path, std::ios::binary);
  if (!archive_file.is_open()) {
    return ArchiveError::CANNOT_CREATE_ARCHIVE;
  }

  uint32_t version = 1;
  archive_file.write(reinterpret_cast<const char*>(&version), sizeof(version));

  size_t file_count = input_files.size();
  archive_file.write(reinterpret_cast<const char*>(&file_count),
                     sizeof(file_count));

  archive_file.write(reinterpret_cast<const char*>(&current_data_bits_),
                     sizeof(current_data_bits_));
  archive_file.write(reinterpret_cast<const char*>(&current_use_global_parity_),
                     sizeof(current_use_global_parity_));

  if (!archive_file.good()) {
    archive_file.close();
    return ArchiveError::WRITE_DATA_FAILED;
  }

  size_t current_data_offset = sizeof(version) + sizeof(file_count) +
                               sizeof(current_data_bits_) +
                               sizeof(current_use_global_parity_);

  for (size_t i = 0; i < input_files.size(); ++i) {
    HafEntry entry;
    ArchiveError result = util::ProcessSingleFile(
        input_files[i], archive_file, current_data_offset, entry,
        current_data_bits_, current_use_global_parity_);
    if (result != ArchiveError::SUCCESS) {
      archive_file.close();
      return result;
    }
  }

  archive_file.close();
  return ArchiveError::SUCCESS;
}

ArchiveError Archive::Append(const std::vector<std::string>& files_to_append) {
  if (files_to_append.empty()) {
    return ArchiveError::NO_INPUT_FILES;
  };

  std::ifstream test_file(archive_path_, std::ios::binary);
  if (!test_file.is_open()) {
    return ArchiveError::ARCHIVE_NOT_FOUND;
  }

  uint32_t version;
  size_t current_count;
  uint8_t data_bits;
  bool use_global_parity;

  test_file.read(reinterpret_cast<char*>(&version), sizeof(version));
  test_file.read(reinterpret_cast<char*>(&current_count),
                 sizeof(current_count));
  test_file.read(reinterpret_cast<char*>(&data_bits), sizeof(data_bits));
  test_file.read(reinterpret_cast<char*>(&use_global_parity),
                 sizeof(use_global_parity));

  if (!test_file.good()) {
    test_file.close();
    return ArchiveError::READ_DATA_FAILED;
  }

  current_data_bits_ = data_bits;
  current_use_global_parity_ = use_global_parity;

  test_file.close();

  std::ofstream archive_file(archive_path_, std::ios::binary | std::ios::app);
  if (!archive_file.is_open()) {
    return ArchiveError::CANNOT_CREATE_ARCHIVE;
  }

  size_t current_data_offset = archive_file.tellp();

  for (size_t i = 0; i < files_to_append.size(); ++i) {
    HafEntry entry;
    ArchiveError result = util::ProcessSingleFile(
        files_to_append[i], archive_file, current_data_offset, entry,
        current_data_bits_, current_use_global_parity_);
    if (result != ArchiveError::SUCCESS) {
      archive_file.close();
      return result;
    }
  }

  archive_file.close();

  std::fstream archive_file_update(
      archive_path_, std::ios::binary | std::ios::in | std::ios::out);
  if (!archive_file_update.is_open()) {
    return ArchiveError::UPDATE_HEADER_FAILED;
  }

  archive_file_update.seekg(sizeof(version) + sizeof(current_count) +
                            sizeof(data_bits) + sizeof(use_global_parity));

  size_t new_count = current_count + files_to_append.size();
  archive_file_update.seekp(sizeof(version) + sizeof(data_bits) +
                            sizeof(use_global_parity));
  archive_file_update.write(reinterpret_cast<const char*>(&new_count),
                            sizeof(new_count));

  archive_file_update.close();
  return ArchiveError::SUCCESS;
}

ArchiveError Archive::List() const {
  std::ifstream archive_file(archive_path_, std::ios::binary);
  if (!archive_file.is_open()) {
    return ArchiveError::ARCHIVE_NOT_FOUND;
  }

  uint32_t version;
  size_t file_count;
  uint8_t data_bits;
  bool use_global_parity;

  archive_file.read(reinterpret_cast<char*>(&version), sizeof(version));
  archive_file.read(reinterpret_cast<char*>(&file_count), sizeof(file_count));
  archive_file.read(reinterpret_cast<char*>(&data_bits), sizeof(data_bits));
  archive_file.read(reinterpret_cast<char*>(&use_global_parity),
                    sizeof(use_global_parity));

  if (!archive_file.good()) {
    return ArchiveError::READ_DATA_FAILED;
  }

  std::cout << "Архив: " << archive_path_ << " (версия " << version << ")"
            << std::endl;
  std::cout << "Количество файлов: " << file_count << std::endl;
  std::cout << "Параметры кодировки: data_bits=" << (int)data_bits
            << ", use_global_parity=" << use_global_parity << std::endl;
  std::cout << "----------------------------------------" << std::endl;

  // Читаем информацию о каждом файле с помощью ReadFileHeader
  for (size_t i = 0; i < file_count; ++i) {
    HafEntry entry;

    // Сохраняем текущую позицию (начало заголовка)
    size_t header_start = archive_file.tellg();

    if (!util::ReadFileHeader(archive_file, entry)) {
      return ArchiveError::READ_DATA_FAILED;
    }

    // Выводим информацию о файле
    std::cout << i + 1 << ". " << entry.file_path << std::endl;
    std::cout << "   Исходный размер: " << entry.file_size << " байт"
              << std::endl;
    std::cout << "   Закодированный размер: " << entry.encoded_file_size
              << " байт" << std::endl;
    std::cout << "   Смещение данных: " << entry.file_data_offset << " байт"
              << std::endl;
    std::cout << "   Битов в последнем блоке: "
              << (int)entry.last_block_data_bits << std::endl;
    std::cout << std::endl;

    // Пропускаем данные файла, переходя к следующему заголовку
    archive_file.seekg(entry.file_data_offset + entry.encoded_file_size);
  }

  archive_file.close();
  return ArchiveError::SUCCESS;
}

ArchiveError Archive::Extract(const std::vector<std::string>& files_to_extract,
                              bool recover_errors,
                              RecoveryStats* recovery_stats) {
  std::ifstream archive_file(archive_path_, std::ios::binary);
  if (!archive_file.is_open()) {
    return ArchiveError::ARCHIVE_NOT_FOUND;
  }

  // 1. Читаем заголовок архива каждый раз при извлечении
  uint32_t version = 0;
  size_t file_count = 0;
  uint8_t data_bits = 0;
  bool use_global_parity = false;

  archive_file.read(reinterpret_cast<char*>(&version), sizeof(version));
  archive_file.read(reinterpret_cast<char*>(&file_count), sizeof(file_count));
  archive_file.read(reinterpret_cast<char*>(&data_bits), sizeof(data_bits));
  archive_file.read(reinterpret_cast<char*>(&use_global_parity),
                    sizeof(use_global_parity));

  if (!archive_file.good()) {
    archive_file.close();
    return ArchiveError::READ_DATA_FAILED;
  }

  // Обновляем текущие параметры
  current_data_bits_ = data_bits;
  current_use_global_parity_ = use_global_parity;

  bool extract_all = files_to_extract.empty();
  size_t extracted_count = 0;
  std::vector<std::string> found_files;

  if (recovery_stats != nullptr) {
    recovery_stats->total_corrected_errors = 0;
    recovery_stats->file_errors.clear();
  }

  // 2. Обрабатываем каждый файл
  for (size_t i = 0; i < file_count; i++) {
    HafEntry entry;

    // Сохраняем позицию начала заголовка
    std::streampos header_start = archive_file.tellg();

    // Читаем заголовок файла
    if (!util::ReadFileHeader(archive_file, entry)) {
      archive_file.close();
      return ArchiveError::READ_DATA_FAILED;
    }

    // Сохраняем позицию после заголовка
    std::streampos after_header = archive_file.tellg();

    // Проверяем, нужно ли извлекать этот файл
    bool should_extract = extract_all;
    if (!extract_all) {
      for (const auto& requested_file : files_to_extract) {
        if (requested_file == entry.file_path) {
          should_extract = true;
          found_files.push_back(requested_file);
          break;
        }
      }
    }

    if (should_extract) {
      // Переходим к данным файла
      archive_file.seekg(entry.file_data_offset);

      // Извлекаем и декодируем файл
      ArchiveError extract_result = util::ExtractSingleFile(
          archive_file, entry, data_bits, use_global_parity, recover_errors,
          recovery_stats);

      if (extract_result != ArchiveError::SUCCESS) {
        archive_file.close();
        return extract_result;
      }

      extracted_count++;
    }

    // Возвращаемся к позиции после заголовка для чтения следующего файла
    // Это важно - мы должны пропустить данные текущего файла
    archive_file.seekg(after_header);

    // Пропускаем данные файла, переходя к следующему заголовку
    // Вычисляем размер данных, которые нужно пропустить
    std::streamoff data_size =
        static_cast<std::streamoff>(entry.encoded_file_size);
    archive_file.seekg(data_size, std::ios::cur);
  }

  archive_file.close();

  // 3. Проверяем что все запрошенные файлы были найдены
  if (!extract_all) {
    for (const auto& requested_file : files_to_extract) {
      if (std::find(found_files.begin(), found_files.end(), requested_file) ==
          found_files.end()) {
        return ArchiveError::FILE_NOT_FOUND;
      }
    }
  }

  return ArchiveError::SUCCESS;
}

ArchiveError Archive::DeleteFiles(
    const std::vector<std::string>& files_to_delete) {
  if (files_to_delete.empty()) {
    return ArchiveError::SUCCESS;
  }
  size_t found_count = 0;

  std::ifstream input_archive(archive_path_, std::ios::binary);
  if (!input_archive.is_open()) {
    return ArchiveError::ARCHIVE_NOT_FOUND;
  }

  // Читаем заголовок архива
  uint32_t version;
  size_t file_count;
  uint8_t data_bits;
  bool use_global_parity;

  input_archive.read(reinterpret_cast<char*>(&version), sizeof(version));
  input_archive.read(reinterpret_cast<char*>(&file_count), sizeof(file_count));
  input_archive.read(reinterpret_cast<char*>(&data_bits), sizeof(data_bits));
  input_archive.read(reinterpret_cast<char*>(&use_global_parity),
                     sizeof(use_global_parity));

  if (!input_archive.good()) {
    input_archive.close();
    return ArchiveError::READ_DATA_FAILED;
  }

  // Создаем временный архив
  std::string temp_archive_path = archive_path_ + ".tmp";
  std::ofstream output_archive(temp_archive_path, std::ios::binary);
  if (!output_archive.is_open()) {
    input_archive.close();
    return ArchiveError::CANNOT_CREATE_ARCHIVE;
  }

  // Записываем заголовок архива (пока со старым количеством файлов)
  output_archive.write(reinterpret_cast<const char*>(&version),
                       sizeof(version));
  output_archive.write(reinterpret_cast<const char*>(&file_count),
                       sizeof(file_count));
  output_archive.write(reinterpret_cast<const char*>(&data_bits),
                       sizeof(data_bits));
  output_archive.write(reinterpret_cast<const char*>(&use_global_parity),
                       sizeof(use_global_parity));

  size_t current_data_offset = output_archive.tellp();
  size_t actually_kept_files = 0;

  // Обрабатываем каждый файл
  for (size_t i = 0; i < file_count; ++i) {
    HafEntry entry;

    // Читаем полный заголовок файла
    if (!util::ReadFileHeader(input_archive, entry)) {
      input_archive.close();
      output_archive.close();
      std::remove(temp_archive_path.c_str());
      return ArchiveError::READ_DATA_FAILED;
    }

    // Проверяем, нужно ли удалять этот файл
    bool should_delete = false;
    for (const auto& file_to_delete : files_to_delete) {
      if (file_to_delete == entry.file_path) {
        should_delete = true;
        found_count++;
        break;
      }
    }

    if (should_delete) {
      // Пропускаем данные файла
      input_archive.seekg(entry.file_data_offset + entry.encoded_file_size);
    } else {
      // Копируем файл в новый архив
      ArchiveError copy_result = util::CopyFileBetweenArchives(
          entry, input_archive, output_archive, current_data_offset);
      if (copy_result != ArchiveError::SUCCESS) {
        input_archive.close();
        output_archive.close();
        std::remove(temp_archive_path.c_str());
        return copy_result;
      }
      actually_kept_files++;
    }
  }

  input_archive.close();
  output_archive.close();

  // Проверяем что нашли все файлы для удаления
  if (found_count != files_to_delete.size()) {
    std::remove(temp_archive_path.c_str());
    return ArchiveError::FILE_NOT_FOUND;
  }

  // Обновляем количество файлов в заголовке
  std::fstream archive_for_update(
      temp_archive_path, std::ios::binary | std::ios::in | std::ios::out);
  if (!archive_for_update.is_open()) {
    std::remove(temp_archive_path.c_str());
    return ArchiveError::UPDATE_HEADER_FAILED;
  }

  archive_for_update.seekp(sizeof(version));
  archive_for_update.write(reinterpret_cast<const char*>(&actually_kept_files),
                           sizeof(actually_kept_files));
  archive_for_update.close();

  // Заменяем старый архив новым
  if (std::remove(archive_path_.c_str()) != 0) {
    std::remove(temp_archive_path.c_str());
    return ArchiveError::UPDATE_HEADER_FAILED;
  }

  if (std::rename(temp_archive_path.c_str(), archive_path_.c_str()) != 0) {
    std::remove(temp_archive_path.c_str());
    return ArchiveError::UPDATE_HEADER_FAILED;
  }

  return ArchiveError::SUCCESS;
}

ArchiveError Archive::Concatenate(const std::string& other_archive_path,
                                  const std::string& output_archive_path) {
  // 1. Открываем оба архива
  std::ifstream this_archive(archive_path_, std::ios::binary);
  std::ifstream other_archive(other_archive_path, std::ios::binary);

  if (!this_archive.is_open() || !other_archive.is_open()) {
    return ArchiveError::ARCHIVE_NOT_FOUND;
  }

  // 2. Читаем заголовки архивов
  uint32_t this_version, other_version;
  size_t this_file_count, other_file_count;
  uint8_t this_data_bits, other_data_bits;
  bool this_use_global_parity, other_use_global_parity;

  this_archive.read(reinterpret_cast<char*>(&this_version),
                    sizeof(this_version));
  this_archive.read(reinterpret_cast<char*>(&this_file_count),
                    sizeof(this_file_count));
  this_archive.read(reinterpret_cast<char*>(&this_data_bits),
                    sizeof(this_data_bits));
  this_archive.read(reinterpret_cast<char*>(&this_use_global_parity),
                    sizeof(this_use_global_parity));

  other_archive.read(reinterpret_cast<char*>(&other_version),
                     sizeof(other_version));
  other_archive.read(reinterpret_cast<char*>(&other_file_count),
                     sizeof(other_file_count));
  other_archive.read(reinterpret_cast<char*>(&other_data_bits),
                     sizeof(other_data_bits));
  other_archive.read(reinterpret_cast<char*>(&other_use_global_parity),
                     sizeof(other_use_global_parity));

  if (!this_archive.good() || !other_archive.good()) {
    return ArchiveError::READ_DATA_FAILED;
  }

  // 3. Выбираем кодировку с наименьшим блоком
  uint8_t output_data_bits = std::min(this_data_bits, other_data_bits);
  bool output_use_global_parity =
      this_use_global_parity && other_use_global_parity;

  // 4. Создаем выходной архив
  std::ofstream output_archive(output_archive_path, std::ios::binary);
  if (!output_archive.is_open()) {
    return ArchiveError::CANNOT_CREATE_ARCHIVE;
  }

  // 5. Записываем заголовок выходного архива
  uint32_t output_version = std::max(this_version, other_version);
  size_t output_file_count = this_file_count + other_file_count;

  output_archive.write(reinterpret_cast<const char*>(&output_version),
                       sizeof(output_version));
  output_archive.write(reinterpret_cast<const char*>(&output_file_count),
                       sizeof(output_file_count));
  output_archive.write(reinterpret_cast<const char*>(&output_data_bits),
                       sizeof(output_data_bits));
  output_archive.write(reinterpret_cast<const char*>(&output_use_global_parity),
                       sizeof(output_use_global_parity));

  size_t current_data_offset = output_archive.tellp();

  // 6. Копируем файлы из первого архива
  HammingEncoder this_encoder(this_data_bits, this_use_global_parity);
  HammingEncoder output_encoder(output_data_bits, output_use_global_parity);

  for (size_t i = 0; i < this_file_count; ++i) {
    HafEntry entry;

    // Читаем заголовок файла
    if (!util::ReadFileHeader(this_archive, entry)) {
      return ArchiveError::READ_DATA_FAILED;
    }

    ArchiveError result;

    // Если кодировки совпадают - просто копируем
    if (this_data_bits == output_data_bits &&
        this_use_global_parity == output_use_global_parity) {
      result = util::CopyFileBetweenArchives(
          entry, this_archive, output_archive, current_data_offset);
    } else {
      // Иначе перекодируем
      result = util::ReencodeSingleFile(entry, this_archive, this_encoder,
                                        output_encoder, output_archive,
                                        current_data_offset);
    }

    if (result != ArchiveError::SUCCESS) {
      return result;
    }

    // Переходим к следующему файлу
    this_archive.seekg(entry.file_data_offset + entry.encoded_file_size);
  }

  // 7. Копируем файлы из второго архива
  HammingEncoder other_encoder(other_data_bits, other_use_global_parity);

  for (size_t i = 0; i < other_file_count; ++i) {
    HafEntry entry;

    // Читаем заголовок файла
    if (!util::ReadFileHeader(other_archive, entry)) {
      return ArchiveError::READ_DATA_FAILED;
    }

    ArchiveError result;

    // Если кодировки совпадают - просто копируем
    if (other_data_bits == output_data_bits &&
        other_use_global_parity == output_use_global_parity) {
      result = util::CopyFileBetweenArchives(
          entry, other_archive, output_archive, current_data_offset);
    } else {
      // Иначе перекодируем
      result = util::ReencodeSingleFile(entry, other_archive, other_encoder,
                                        output_encoder, output_archive,
                                        current_data_offset);
    }

    if (result != ArchiveError::SUCCESS) {
      return result;
    }

    // Переходим к следующему файлу
    other_archive.seekg(entry.file_data_offset + entry.encoded_file_size);
  }

  output_archive.close();
  return ArchiveError::SUCCESS;
}

ArchiveError Archive::CheckArchive(RecoveryStats* stats) {
  std::ifstream archive_file(archive_path_, std::ios::binary);

  if (!archive_file.is_open()) {
    return ArchiveError::ARCHIVE_NOT_FOUND;
  }

  uint32_t version;
  size_t file_count;
  uint8_t data_bits;
  bool use_global_parity;

  archive_file.read(reinterpret_cast<char*>(&version), sizeof(version));
  archive_file.read(reinterpret_cast<char*>(&file_count), sizeof(file_count));
  archive_file.read(reinterpret_cast<char*>(&data_bits), sizeof(data_bits));
  archive_file.read(reinterpret_cast<char*>(&use_global_parity),
                    sizeof(use_global_parity));

  if (!archive_file.good()) {
    archive_file.close();
    return ArchiveError::READ_DATA_FAILED;
  }

  HammingEncoder encoder(data_bits, use_global_parity);
  size_t code_bits = encoder.getCodeBits();

  if (stats != nullptr) {
    stats->total_corrected_errors = 0;
    stats->file_errors.clear();
  }

  for (size_t i = 0; i < file_count; ++i) {
    HafEntry entry;

    // Читаем заголовок файла
    if (!util::ReadFileHeader(archive_file, entry)) {
      archive_file.close();
      return ArchiveError::READ_DATA_FAILED;
    }

    // Сохраняем позицию после заголовка
    std::streampos after_header = archive_file.tellg();

    // Читаем закодированные данные
    archive_file.seekg(entry.file_data_offset);
    std::vector<char> encoded_data(entry.encoded_file_size);
    archive_file.read(encoded_data.data(), encoded_data.size());

    if (!archive_file.good()) {
      archive_file.close();
      return ArchiveError::READ_DATA_FAILED;
    }

    // Преобразуем байты в биты
    std::vector<bool> all_bits;
    for (char byte_char : encoded_data) {
      uint8_t byte = static_cast<uint8_t>(byte_char);
      std::vector<bool> bits(8);
      for (int bit_pos = 0; bit_pos < 8; ++bit_pos) {
        bits[bit_pos] = (byte >> (7 - bit_pos)) & 1;
      }
      all_bits.insert(all_bits.end(), bits.begin(), bits.end());
    }

    size_t correctable_errors = 0;    // Количество исправленных ошибок
    size_t uncorrectable_blocks = 0;  // Количество неисправимых блоков

    // Проверяем каждый кодовый блок
    for (size_t j = 0; j + code_bits <= all_bits.size(); j += code_bits) {
      std::vector<bool> code_block(all_bits.begin() + j,
                                   all_bits.begin() + j + code_bits);
      std::vector<bool> original_block = code_block;

      // Декодируем блок
      auto result = encoder.decode(code_block);
      bool success = result.second;

      if (!success) {
        // Неисправимая ошибка (двойная ошибка при SECDED)
        uncorrectable_blocks++;
      } else {
        // Проверяем, были ли исправлены ошибки
        for (size_t k = 0; k < code_bits; k++) {
          if (code_block[k] != original_block[k]) {
            correctable_errors++;
          }
        }
      }
    }

    // Собираем статистику
    if (stats != nullptr) {
      size_t total_file_errors = correctable_errors + uncorrectable_blocks;
      if (total_file_errors > 0) {
        stats->total_corrected_errors += total_file_errors;
        stats->file_errors.emplace_back(entry.file_path, total_file_errors);
      }
    }

    // Возвращаемся к позиции после заголовка для чтения следующего файла
    archive_file.seekg(after_header);

    // Пропускаем данные файла
    archive_file.seekg(entry.file_data_offset + entry.encoded_file_size);
  }

  archive_file.close();
  return ArchiveError::SUCCESS;
}

}  // namespace hamarc
