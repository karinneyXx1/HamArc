#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace hamarc {

enum class Operation {
  CREATE,
  LIST,
  EXTRACT,
  APPEND,
  DELETE,
  CONCATENATE,
  UNKNOWN
};

struct ProgramOptions {
  Operation operation = Operation::UNKNOWN;
  std::string archive_path;
  std::vector<std::string> input_files;
  std::vector<std::string> files_to_extract;
  std::vector<std::string> files_to_delete;
  std::string other_archive_path;
  std::string output_archive_path;
  uint8_t data_bits = 8;  // по умолчанию 8 бит (7,4 код Хэмминга)
  bool use_global_parity = true;
  bool recover_errors = false;
  double error_probability = 0.0;  // вероятность ошибки
};

class CommandLineParser {
 public:
  // Основной публичный метод - парсит аргументы и возвращает структуру с
  // настройками
  static ProgramOptions parse(int argc, char* argv[]);

 private:
  // Вспомогательные приватные методы:

  // Показывает справку по использованию программы
  static void show_help();

  // Покажает информацию о версии программы
  static void show_version();

  // Вычисляет оптимальный размер блока кодирования на основе вероятности ошибки
  static uint8_t determine_block_size(double probability);

  // Проверяет корректность полученных опций (валидация)
  static void validate_options(const ProgramOptions& options);
};

}  // namespace hamarc