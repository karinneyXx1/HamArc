#include "util.h"

#include <sys/stat.h>

#include <cstdio>
#include <cstring>
#include <iostream>

#include "HammingEncoder.h"
#include "archive.h"

#define MAX_BUFFER_SIZE 4096
#define MAX_ENCODED_BUFFER_SIZE 4096 * 2

namespace hamarc {
namespace util {

bool GetFileSize(const std::string& path, size_t& size) {
  struct stat stat_buf;
  if (stat(path.c_str(), &stat_buf) == 0) {
    size = stat_buf.st_size;
    return true;
  }
  return false;
}

bool WriteFileHeader(std::ofstream& archive_file,
                     const HafEntry& current_file) {
  // 1. Длина пути файла
  int32_t path_length = current_file.file_path.length();
  archive_file.write(reinterpret_cast<const char*>(&path_length),
                     sizeof(path_length));
  if (!archive_file.good()) {
    return false;
  }

  // 2. Сам путь файла
  archive_file.write(current_file.file_path.c_str(), path_length);
  if (!archive_file.good()) {
    return false;
  }

  // 3. Размер исходного файла
  archive_file.write(reinterpret_cast<const char*>(&current_file.file_size),
                     sizeof(current_file.file_size));
  if (!archive_file.good()) {
    return false;
  }

  // 4. Размер закодированного файла
  archive_file.write(
      reinterpret_cast<const char*>(&current_file.encoded_file_size),
      sizeof(current_file.encoded_file_size));
  if (!archive_file.good()) {
    return false;
  }

  // 5. Смещение данных файла в архиве
  archive_file.write(
      reinterpret_cast<const char*>(&current_file.file_data_offset),
      sizeof(current_file.file_data_offset));
  if (!archive_file.good()) {
    return false;
  }

  // 6. Количество бит в последнем блоке (новое поле)
  archive_file.write(
      reinterpret_cast<const char*>(&current_file.last_block_data_bits),
      sizeof(current_file.last_block_data_bits));
  if (!archive_file.good()) {
    return false;
  }

  return archive_file.good();
}

bool ReadFileHeader(std::ifstream& archive_file, HafEntry& entry) {
  // 1. Длина пути файла
  int32_t path_length;
  archive_file.read(reinterpret_cast<char*>(&path_length), sizeof(path_length));
  if (!archive_file.good()) {
    return false;
  }

  // 2. Проверяем, что длина пути разумная
  if (path_length < 0 || path_length > 10000) {
    return false;
  }

  // 3. Сам путь файла
  std::vector<char> path_buffer(path_length + 1);
  archive_file.read(path_buffer.data(), path_length);
  if (!archive_file.good()) {
    return false;
  }
  path_buffer[path_length] = '\0';
  entry.file_path = std::string(path_buffer.data());

  // 4. Размер исходного файла
  archive_file.read(reinterpret_cast<char*>(&entry.file_size),
                    sizeof(entry.file_size));
  if (!archive_file.good()) {
    return false;
  }

  // 5. Размер закодированного файла
  archive_file.read(reinterpret_cast<char*>(&entry.encoded_file_size),
                    sizeof(entry.encoded_file_size));
  if (!archive_file.good()) {
    return false;
  }

  // 6. Смещение данных файла в архиве
  archive_file.read(reinterpret_cast<char*>(&entry.file_data_offset),
                    sizeof(entry.file_data_offset));
  if (!archive_file.good()) {
    return false;
  }

  // 7. Количество бит в последнем блоке (новое поле)
  archive_file.read(reinterpret_cast<char*>(&entry.last_block_data_bits),
                    sizeof(entry.last_block_data_bits));
  if (!archive_file.good()) {
    return false;
  }

  return true;
}

ArchiveError ProcessSingleFile(const std::string& current_file_path,
                               std::ofstream& archive_file,
                               size_t& current_data_offset,
                               HafEntry& output_entry, uint8_t data_bits,
                               bool use_global_parity) {
  // 1. Открываем исходный файл
  std::ifstream current_file(current_file_path, std::ios::binary);
  if (!current_file.is_open()) {
    return ArchiveError::CANNOT_GET_FILE_SIZE;
  }

  // 2. Получаем размер файла
  size_t current_file_size = 0;
  if (!GetFileSize(current_file_path, current_file_size)) {
    return ArchiveError::CANNOT_GET_FILE_SIZE;
  }

  static size_t file_counter = 0;
  size_t encoded_file_size = 0;

  // 3. Создаем временный файл для кодирования
  std::string encoded_temp_file_path =
      "hamarc_temp_" + std::to_string(file_counter++) + ".bin";

  // 4. Кодируем файл с использованием HammingEncoder
  HammingEncoder encoder(data_bits, use_global_parity);

  std::ifstream input_file(current_file_path, std::ios::binary);
  std::ofstream temp_file(encoded_temp_file_path, std::ios::binary);

  if (!input_file.is_open() || !temp_file.is_open()) {
    return ArchiveError::CANNOT_OPEN_TEMP_FILE;
  }

  size_t last_block_data_bits = 0;
  if (!encoder.encodeFile(input_file, temp_file, last_block_data_bits)) {
    return ArchiveError::ENCODING_FAILED;
  }

  input_file.close();
  temp_file.close();

  // 5. Получаем размер закодированного файла
  if (!GetFileSize(encoded_temp_file_path, encoded_file_size)) {
    std::remove(encoded_temp_file_path.c_str());
    return ArchiveError::CANNOT_GET_FILE_SIZE;
  }

  // 6. Заполняем структуру HafEntry
  output_entry.file_path = current_file_path;
  output_entry.file_size = current_file_size;
  output_entry.encoded_file_size = encoded_file_size;
  output_entry.last_block_data_bits =
      static_cast<uint8_t>(last_block_data_bits);

  // 7. Вычисляем размер заголовка файла
  size_t header_size = sizeof(int32_t) + output_entry.file_path.length() +
                       sizeof(output_entry.file_size) +
                       sizeof(output_entry.encoded_file_size) +
                       sizeof(output_entry.file_data_offset) +
                       sizeof(output_entry.last_block_data_bits);

  size_t data_position = current_data_offset + header_size;
  output_entry.file_data_offset = data_position;

  // 8. Записываем заголовок файла
  archive_file.seekp(static_cast<std::streamoff>(current_data_offset));
  if (!WriteFileHeader(archive_file, output_entry)) {
    std::remove(encoded_temp_file_path.c_str());
    return ArchiveError::WRITE_DATA_FAILED;
  }

  // 9. Записываем закодированные данные
  archive_file.seekp(static_cast<std::streamoff>(data_position));
  std::ifstream temp_file_read(encoded_temp_file_path, std::ios::binary);
  if (!temp_file_read.is_open()) {
    std::remove(encoded_temp_file_path.c_str());
    return ArchiveError::CANNOT_OPEN_TEMP_FILE;
  }

  char temp_buffer[MAX_ENCODED_BUFFER_SIZE];
  bool success = true;

  while (temp_file_read.read(temp_buffer, sizeof(temp_buffer)) ||
         temp_file_read.gcount() > 0) {
    size_t bytes_read = temp_file_read.gcount();
    archive_file.write(temp_buffer, bytes_read);
    if (!archive_file.good()) {
      success = false;
      break;
    }
  }

  temp_file_read.close();
  std::remove(encoded_temp_file_path.c_str());

  if (!success) {
    return ArchiveError::WRITE_DATA_FAILED;
  }

  // 10. Обновляем смещение для следующего файла
  current_data_offset = data_position + encoded_file_size;

  return ArchiveError::SUCCESS;
}

ArchiveError ExtractSingleFile(std::ifstream& archive_file,
                               const HafEntry& entry, uint8_t data_bits,
                               bool use_global_parity, bool recover_errors,
                               Archive::RecoveryStats* recovery_stats) {
  // 1. Переходим к данным файла в архиве
  archive_file.seekg(static_cast<std::streamoff>(entry.file_data_offset));

  // 2. Создаем временный файл для закодированных данных
  std::string temp_encoded_path =
      "extract_temp_" + std::to_string(entry.file_data_offset) + ".bin";
  std::ofstream temp_file(temp_encoded_path, std::ios::binary);

  if (!temp_file.is_open()) {
    return ArchiveError::CANNOT_CREATE_TEMP_FILE;
  }

  // 3. Читаем закодированные данные из архива во временный файл
  char buffer[MAX_ENCODED_BUFFER_SIZE];
  size_t bytes_remaining = entry.encoded_file_size;

  while (bytes_remaining > 0) {
    size_t bytes_to_read = std::min(sizeof(buffer), bytes_remaining);
    archive_file.read(buffer, bytes_to_read);

    if (archive_file.gcount() != static_cast<std::streamsize>(bytes_to_read)) {
      temp_file.close();
      std::remove(temp_encoded_path.c_str());
      return ArchiveError::READ_DATA_FAILED;
    }

    temp_file.write(buffer, bytes_to_read);
    bytes_remaining -= bytes_to_read;
  }

  temp_file.close();

  // 4. Подготавливаем путь для выходного файла
  size_t last_slash = entry.file_path.find_last_of("/\\");
  std::string directory = "";
  std::string filename = entry.file_path;

  if (last_slash != std::string::npos) {
    directory = entry.file_path.substr(0, last_slash + 1);
    filename = entry.file_path.substr(last_slash + 1);
  }

  std::string output_path = filename;

  // 5. Декодируем данные используя новый HammingEncoder
  HammingEncoder decoder(data_bits, use_global_parity);

  std::ifstream temp_encoded_file(temp_encoded_path, std::ios::binary);
  std::ofstream output_file(output_path, std::ios::binary);

  if (!temp_encoded_file.is_open() || !output_file.is_open()) {
    std::remove(temp_encoded_path.c_str());
    return ArchiveError::CANNOT_CREATE_OUTPUT_FILE;
  }

  // 6. Используем новый декодер с подсчетом ошибок
  auto [decode_success, corrected_errors] = decoder.decodeFile(
      temp_encoded_file, output_file, entry.last_block_data_bits);

  temp_encoded_file.close();
  output_file.close();
  std::remove(temp_encoded_path.c_str());

  if (!decode_success) {
    // Обнаружены неисправимые ошибки
    return ArchiveError::DECODING_FAILED;
  }

  // 7. Сбор статистики по исправленным ошибкам
  if (recover_errors && recovery_stats != nullptr && corrected_errors > 0) {
    recovery_stats->total_corrected_errors += corrected_errors;
    recovery_stats->file_errors.emplace_back(entry.file_path, corrected_errors);
  }

  return ArchiveError::SUCCESS;
}

ArchiveError CopyFileBetweenArchives(const HafEntry& entry,
                                     std::ifstream& input_archive,
                                     std::ofstream& output_archive,
                                     size_t& current_data_offset) {
  HafEntry new_entry = entry;

  // Вычисляем размер заголовка с учетом нового поля
  size_t header_size = sizeof(int32_t) + new_entry.file_path.length() +
                       sizeof(new_entry.file_size) +
                       sizeof(new_entry.encoded_file_size) +
                       sizeof(new_entry.file_data_offset) +
                       sizeof(new_entry.last_block_data_bits);

  size_t data_position = current_data_offset + header_size;
  new_entry.file_data_offset = data_position;

  // Записываем заголовок файла
  output_archive.seekp(static_cast<std::streamoff>(current_data_offset));
  if (!WriteFileHeader(output_archive, new_entry)) {
    return ArchiveError::WRITE_DATA_FAILED;
  }

  // Копируем данные файла
  output_archive.seekp(static_cast<std::streamoff>(data_position));
  input_archive.seekg(static_cast<std::streamoff>(entry.file_data_offset));

  char buffer[MAX_ENCODED_BUFFER_SIZE];
  size_t remaining = entry.encoded_file_size;
  bool success = true;

  while (remaining > 0 && success) {
    size_t to_read = std::min(remaining, sizeof(buffer));
    input_archive.read(buffer, static_cast<std::streamsize>(to_read));
    size_t bytes_read = static_cast<size_t>(input_archive.gcount());

    if (bytes_read == 0) break;

    output_archive.write(buffer, static_cast<std::streamsize>(bytes_read));
    success = output_archive.good();
    remaining -= bytes_read;
  }

  if (!success || remaining > 0) {
    return ArchiveError::WRITE_DATA_FAILED;
  }

  current_data_offset = data_position + entry.encoded_file_size;
  return ArchiveError::SUCCESS;
}

ArchiveError WriteFileToArchive(const HafEntry& entry,
                                const std::string& data_file_path,
                                std::ofstream& output_archive,
                                size_t& current_data_offset) {
  // Вычисляем размер заголовка
  size_t header_size =
      sizeof(int32_t) + entry.file_path.length() + sizeof(entry.file_size) +
      sizeof(entry.encoded_file_size) + sizeof(entry.file_data_offset) +
      sizeof(entry.last_block_data_bits);

  size_t data_position = current_data_offset + header_size;

  // Создаем временную запись с правильным смещением
  HafEntry temp_entry = entry;
  temp_entry.file_data_offset = data_position;

  // Записываем заголовок
  output_archive.seekp(current_data_offset);
  if (!WriteFileHeader(output_archive, temp_entry)) {
    return ArchiveError::WRITE_DATA_FAILED;
  }

  // Копируем данные из временного файла
  output_archive.seekp(data_position);
  std::ifstream data_file(data_file_path, std::ios::binary);
  if (!data_file.is_open()) {
    return ArchiveError::READ_DATA_FAILED;
  }

  char buffer[4096];
  while (data_file.read(buffer, sizeof(buffer)) || data_file.gcount() > 0) {
    output_archive.write(buffer, data_file.gcount());
    if (!output_archive.good()) {
      return ArchiveError::WRITE_DATA_FAILED;
    }
  }

  data_file.close();
  current_data_offset = data_position + entry.encoded_file_size;
  return ArchiveError::SUCCESS;
}

ArchiveError ReencodeSingleFile(const HafEntry& entry,
                                std::ifstream& source_archive,
                                HammingEncoder& source_encoder,
                                HammingEncoder& target_encoder,
                                std::ofstream& output_archive,
                                size_t& current_data_offset) {
  // Читаем закодированные данные
  std::vector<char> encoded_data(entry.encoded_file_size);
  source_archive.seekg(entry.file_data_offset);
  source_archive.read(encoded_data.data(), encoded_data.size());

  if (!source_archive.good()) {
    return ArchiveError::READ_DATA_FAILED;
  }

  // Декодируем с исходными параметрами
  std::string temp_decoded = "temp_decode.bin";
  {
    std::ofstream temp_out(temp_decoded, std::ios::binary);

    // Создаем временный файл для входных данных
    std::string temp_input = "temp_input.bin";
    {
      std::ofstream input_file(temp_input, std::ios::binary);
      input_file.write(encoded_data.data(), encoded_data.size());
    }

    std::ifstream temp_in(temp_input, std::ios::binary);
    size_t last_block_bits = entry.last_block_data_bits;
    auto [decode_success, errors] =
        source_encoder.decodeFile(temp_in, temp_out, last_block_bits);

    std::remove(temp_input.c_str());

    if (!decode_success) {
      std::remove(temp_decoded.c_str());
      return ArchiveError::DECODING_FAILED;
    }
  }

  // Кодируем с новыми параметрами
  std::string temp_recoded = "temp_recode.bin";
  size_t new_last_block_bits = 0;
  {
    std::ifstream temp_in(temp_decoded, std::ios::binary);
    std::ofstream temp_out(temp_recoded, std::ios::binary);

    if (!target_encoder.encodeFile(temp_in, temp_out, new_last_block_bits)) {
      std::remove(temp_decoded.c_str());
      return ArchiveError::ENCODING_FAILED;
    }
  }

  // Получаем размер перекодированного файла
  size_t new_encoded_size = 0;
  {
    std::ifstream size_check(temp_recoded, std::ios::binary | std::ios::ate);
    new_encoded_size = size_check.tellg();
    size_check.close();
  }

  // Обновляем запись файла
  HafEntry new_entry = entry;
  new_entry.last_block_data_bits = static_cast<uint8_t>(new_last_block_bits);
  new_entry.encoded_file_size = new_encoded_size;

  // Записываем заголовок
  size_t header_size = sizeof(int32_t) + new_entry.file_path.length() +
                       sizeof(new_entry.file_size) +
                       sizeof(new_entry.encoded_file_size) +
                       sizeof(new_entry.file_data_offset) +
                       sizeof(new_entry.last_block_data_bits);

  size_t data_position = current_data_offset + header_size;
  new_entry.file_data_offset = data_position;

  output_archive.seekp(current_data_offset);
  if (!WriteFileHeader(output_archive, new_entry)) {
    std::remove(temp_decoded.c_str());
    std::remove(temp_recoded.c_str());
    return ArchiveError::WRITE_DATA_FAILED;
  }

  // Копируем перекодированные данные
  output_archive.seekp(data_position);
  std::ifstream data_file(temp_recoded, std::ios::binary);
  if (!data_file.is_open()) {
    std::remove(temp_decoded.c_str());
    std::remove(temp_recoded.c_str());
    return ArchiveError::READ_DATA_FAILED;
  }

  char buffer[4096];
  while (data_file.read(buffer, sizeof(buffer)) || data_file.gcount() > 0) {
    output_archive.write(buffer, data_file.gcount());
    if (!output_archive.good()) {
      data_file.close();
      std::remove(temp_decoded.c_str());
      std::remove(temp_recoded.c_str());
      return ArchiveError::WRITE_DATA_FAILED;
    }
  }

  data_file.close();
  current_data_offset = data_position + new_encoded_size;

  // Очищаем временные файлы
  std::remove(temp_decoded.c_str());
  std::remove(temp_recoded.c_str());

  return ArchiveError::SUCCESS;
}

}  // namespace util
}  // namespace hamarc