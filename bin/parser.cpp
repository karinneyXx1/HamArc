#include "parser.h"

#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace hamarc {
void CommandLineParser::show_help() {
  std::cout << "Основные операции:\n"
            << "  -c, --create                 Создать новый архив\n"
            << "  -l, --list                   Показать содержимое архива\n"
            << "  -x, --extract [ФАЙЛЫ...]     Извлечь файлы из архива\n"
            << "  -a, --append                 Добавить файлы в архив\n"
            << "  -d, --delete [ФАЙЛЫ...]      Удалить файлы из архива\n"
            << "  -A, --concatenate            Объединить два архива\n\n"

            << "Общие опции:\n"
            << "  -f, --file=ARCHIVE           Указать архивный файл\n"
            << "  -o, --output=ARCHIVE         Указать выходной архив (для "
               "объединения)\n\n"

            << "Параметры кодирования:\n"
            << "  --error-probability=P        Вероятность ошибки (0.0-1.0)\n"
            << "  --no-global-parity           Отключить глобальный бит "
               "четности (SECDED)\n"

            << "Информация:\n"
            << "  -h, --help                   Показать эту справку\n"
            << "  --version                    Показать версию\n\n"

            << "Примеры:\n"
            << "  hamarc -c -f archive.haf file1.txt file2.bin\n"
            << "  hamarc -l -f archive.haf\n"
            << "  hamarc -a -f archive.haf newfile.txt\n"
            << "  hamarc -d -f archive.haf file1.txt\n"
            << "  hamarc -A -f archive1.haf archive2.haf -o combined.haf\n"
            << "  hamarc -c -f archive.haf --error-probability=0.01 file1.txt\n"
            << std::endl;
}

uint8_t CommandLineParser::determine_block_size(double probability) {
  if (probability <= 0.0) {
    return 8;  // по умолчанию (7,4) код
  }

  // Эвристика: чем выше вероятность ошибки, тем меньше информационных битов
  // для лучшей коррекции
  if (probability < 0.001) {        // 0.1%
    return 32;                      // (38,32) код - высокая эффективность
  } else if (probability < 0.01) {  // 1%
    return 16;                      // (22,16) код - хорошая коррекция
  } else if (probability < 0.05) {  // 5%
    return 8;                       // (12,8) код - средняя коррекция
  } else if (probability < 0.1) {   // 10%
    return 4;                       // (7,4) код - сильная коррекция
  } else {                          // >10%
    return 2;                       // (5,2) код - максимальная коррекция
  }
}

void CommandLineParser::validate_options(const ProgramOptions& config) {
  switch (config.operation) {
    case Operation::CREATE:
      if (config.archive_path.empty()) {
        throw std::invalid_argument(
            "Для создания архива необходимо указать --file");
      }
      if (config.input_files.empty()) {
        throw std::invalid_argument(
            "Для создания архива необходимо указать файлы");
      }
      break;

    case Operation::LIST:
      if (config.archive_path.empty()) {
        throw std::invalid_argument(
            "Для просмотра архива необходимо указать --file");
      }
      break;

    case Operation::EXTRACT:
      if (config.archive_path.empty()) {
        throw std::invalid_argument("Для извлечения необходимо указать --file");
      }
      break;

    case Operation::APPEND:
      if (config.archive_path.empty()) {
        throw std::invalid_argument(
            "Для добавления файлов необходимо указать --file");
      }
      if (config.input_files.empty()) {
        throw std::invalid_argument("Для добавления необходимо указать файлы");
      }
      break;

    case Operation::DELETE:
      if (config.archive_path.empty()) {
        throw std::invalid_argument(
            "Для удаления файлов необходимо указать --file");
      }
      if (config.files_to_delete.empty()) {
        throw std::invalid_argument("Для удаления необходимо указать файлы");
      }
      break;

    case Operation::CONCATENATE:
      if (config.archive_path.empty() || config.other_archive_path.empty()) {
        throw std::invalid_argument(
            "Для объединения необходимо указать два архива");
      }
      if (config.output_archive_path.empty()) {
        throw std::invalid_argument(
            "Для объединения необходимо указать --output");
      }
      break;

    case Operation::UNKNOWN:
      throw std::invalid_argument("Не указана операция");
      break;
  }

  // Проверка параметров кодирования
  if (config.data_bits < 1 || config.data_bits > 64) {
    throw std::invalid_argument("data-bits должен быть в диапазоне 1-64");
  }

  if (config.error_probability < 0.0 || config.error_probability > 1.0) {
    throw std::invalid_argument(
        "Вероятность ошибки должна быть в диапазоне 0.0-1.0");
  }
}

ProgramOptions CommandLineParser::parse(int argc, char* argv[]) {
  ProgramOptions opts;
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg.find("--gtest") == 0) {
      // Это аргумент Google Test, возвращаем пустые опции
      return opts;
    }
  }

  if (argc < 2) {
    show_help();
    throw std::invalid_argument("Недостаточно аргументов");
  }

  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];

    // Короткие опции
    if (arg == "-c" || arg == "--create") {
      opts.operation = Operation::CREATE;
    } else if (arg == "-l" || arg == "--list") {
      opts.operation = Operation::LIST;
    } else if (arg == "-x" || arg == "--extract") {
      opts.operation = Operation::EXTRACT;
    } else if (arg == "-a" || arg == "--append") {
      opts.operation = Operation::APPEND;
    } else if (arg == "-d" || arg == "--delete") {
      opts.operation = Operation::DELETE;
    } else if (arg == "-A" || arg == "--concatenate") {
      opts.operation = Operation::CONCATENATE;
    }
    // Опции с параметрами
    else if (arg.find("--file=") == 0) {
      opts.archive_path = arg.substr(7);
    } else if (arg == "-f" && i + 1 < argc) {
      opts.archive_path = argv[++i];
    } else if (arg.find("--output=") == 0) {
      opts.output_archive_path = arg.substr(9);
    } else if (arg == "-o" && i + 1 < argc) {
      opts.output_archive_path = argv[++i];
    } else if (arg.find("--data-bits=") == 0) {
      opts.data_bits = static_cast<uint8_t>(std::stoi(arg.substr(12)));
    } else if (arg.find("--error-probability=") == 0) {
      opts.error_probability = std::stod(arg.substr(20));
      // Автоматически вычисляем размер блока на основе вероятности ошибки
      opts.data_bits = determine_block_size(opts.error_probability);
    } else if (arg == "--no-global-parity") {
      opts.use_global_parity = false;
    } else if (arg == "--recover-errors") {
      opts.recover_errors = true;
    } else if (arg == "--version") {
      show_help();
      exit(0);
    } else if (arg == "--help" || arg == "-h") {
      show_help();
      exit(0);
    }
    // Свободные аргументы (имена файлов)
    else if (arg[0] != '-') {
      if (opts.operation == Operation::CONCATENATE) {
        if (opts.archive_path.empty()) {
          opts.archive_path = arg;
        } else if (opts.other_archive_path.empty()) {
          opts.other_archive_path = arg;
        }
      } else if (opts.operation == Operation::EXTRACT &&
                 !opts.files_to_extract.empty()) {
        opts.files_to_extract.push_back(arg);
      } else if (opts.operation == Operation::DELETE) {
        opts.files_to_delete.push_back(arg);
      } else {
        opts.input_files.push_back(arg);
      }
    } else {
      std::cerr << "Неизвестный аргумент: " << arg << std::endl;
      show_help();
      throw std::invalid_argument("Неизвестный аргумент");
    }
  }

  validate_options(opts);
  return opts;
}
}  // namespace hamarc