#include "parser.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace hamarc {
void CommandLineParser::ShowHelp() {
  std::cout << "Основные операции:\n"
            << "  -c, --create                 Создать новый архив\n"
            << "  -l, --list                   Показать содержимое архива\n"
            << "  -x, --extract [ФАЙЛЫ...]     Извлечь файлы из архива\n"
            << "  -a, --append                 Добавить файлы в архив\n"
            << "  -d, --delete [ФАЙЛЫ...]      Удалить файлы из архива\n"
            << "  -A, --concatenate            Объединить два архива\n\n"

            << "Общие опции:\n"
            << "  -f, --file=ARCHIVE           Указать архивный файл\n"
            << "  -o, --output=ARCHIVE         Указать выходной файл\n"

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

uint8_t CommandLineParser::DetermineBlockSize(double probability) {
  if (probability <= 0.0) {
    return 32;
  }

  if (probability < 0.001) {
    return 32;
  } else if (probability < 0.01) {
    return 16;
  } else if (probability < 0.05) {
    return 8;
  } else if (probability < 0.1) {
    return 4;
  } else {
    return 2;
  }
}

void CommandLineParser::ValidateOptions(const ProgramOptions& config) {
  switch (config.operation) {
    case Operation::kCreate:
      if (config.archive_path.empty()) {
        throw std::invalid_argument(
            "Для создания архива необходимо указать --file");
      }
      if (config.input_files.empty()) {
        throw std::invalid_argument(
            "Для создания архива необходимо указать файлы");
      }
      break;

    case Operation::kList:
      if (config.archive_path.empty()) {
        throw std::invalid_argument(
            "Для просмотра архива необходимо указать --file");
      }
      break;

    case Operation::kExtract:
      if (config.archive_path.empty()) {
        throw std::invalid_argument("Для извлечения необходимо указать --file");
      }
      break;

    case Operation::kAppend:
      if (config.archive_path.empty()) {
        throw std::invalid_argument(
            "Для добавления файлов необходимо указать --file");
      }
      if (config.input_files.empty()) {
        throw std::invalid_argument("Для добавления необходимо указать файлы");
      }
      break;

    case Operation::kDelete:
      if (config.archive_path.empty()) {
        throw std::invalid_argument(
            "Для удаления файлов необходимо указать --file");
      }
      if (config.files_to_delete.empty()) {
        throw std::invalid_argument("Для удаления необходимо указать файлы");
      }
      break;

    case Operation::kConcatenate:
      if (config.archive_path.empty() || config.other_archive_path.empty()) {
        throw std::invalid_argument(
            "Для объединения необходимо указать два архива");
      }
      if (config.output_archive_path.empty()) {
        throw std::invalid_argument(
            "Для объединения необходимо указать --output");
      }
      break;

    case Operation::kUnknown:
      throw std::invalid_argument("Не указана операция");
      break;
  }

  if (config.data_bits < 1 || config.data_bits > 64) {
    throw std::invalid_argument("data-bits должен быть в диапазоне 1-64");
  }

  if (config.error_probability < 0.0 || config.error_probability > 1.0) {
    throw std::invalid_argument(
        "Вероятность ошибки должна быть в диапазоне 0.0-1.0");
  }
}

ProgramOptions CommandLineParser::Parse(int argc, char* argv[]) {
  ProgramOptions opts;
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg.find("--gtest") == 0) {
      return opts;
    }
  }

  if (argc < 2) {
    ShowHelp();
    throw std::invalid_argument("Недостаточно аргументов");
  }

  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];

    if (arg == "-c" || arg == "--create") {
      opts.operation = Operation::kCreate;
    } else if (arg == "-l" || arg == "--list") {
      opts.operation = Operation::kList;
    } else if (arg == "-x" || arg == "--extract") {
      opts.operation = Operation::kExtract;
    } else if (arg == "-a" || arg == "--append") {
      opts.operation = Operation::kAppend;
    } else if (arg == "-d" || arg == "--delete") {
      opts.operation = Operation::kDelete;
    } else if (arg == "-A" || arg == "--concatenate") {
      opts.operation = Operation::kConcatenate;
    } else if (arg.find("--file=") == 0) {
      opts.archive_path = arg.substr(7);
    } else if (arg == "-f" && i + 1 < argc) {
      opts.archive_path = argv[++i];
    } else if (arg.find("--output=") == 0) {
      opts.output_archive_path = arg.substr(9);
    } else if (arg == "-o" && i + 1 < argc) {
      opts.output_archive_path = argv[++i];
    } else if (arg.find("--error-probability=") == 0) {
      opts.error_probability = std::stod(arg.substr(20));
      opts.data_bits = DetermineBlockSize(opts.error_probability);
    } else if (arg == "--no-global-parity") {
      opts.use_global_parity = false;
    } else if (arg == "--version") {
      ShowHelp();
      exit(0);
    } else if (arg == "--help" || arg == "-h") {
      ShowHelp();
      exit(0);
    } else if (arg[0] != '-') {
      if (opts.operation == Operation::kConcatenate) {
        if (opts.archive_path.empty()) {
          opts.archive_path = arg;
        } else if (opts.other_archive_path.empty()) {
          opts.other_archive_path = arg;
        }
      }

      else if (opts.operation == Operation::kExtract) {
        opts.files_to_extract.push_back(arg);
      }

      else if (opts.operation == Operation::kDelete) {
        opts.files_to_delete.push_back(arg);
      } else {
        opts.input_files.push_back(arg);
      }
    } else {
      std::cerr << "Неизвестный аргумент: " << arg << std::endl;
      ShowHelp();
      throw std::invalid_argument("Неизвестный аргумент");
    }
  }

  ValidateOptions(opts);
  return opts;
}
}  // namespace hamarc