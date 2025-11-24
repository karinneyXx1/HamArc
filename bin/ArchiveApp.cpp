#include "ArchiveApp.h"

#include <exception>
#include <iostream>

namespace hamarc {

int ArchiveApp::run(int argc, char* argv[]) {
  try {
    ProgramOptions opts = CommandLineParser::parse(argc, argv);
    return runWithOptions(opts);
  } catch (const std::exception& ex) {
    std::cerr << "Ошибка: " << ex.what() << std::endl;
    return 1;
  } catch (...) {
    std::cerr << "Неизвестная ошибка." << std::endl;
    return 1;
  }
}

int ArchiveApp::runWithOptions(const ProgramOptions& opts) {
  ArchiveError err = executeOperation(opts);
  if (err != ArchiveError::SUCCESS) {
    printError(err);
    return 2;
  }
  return 0;
}

ArchiveError ArchiveApp::executeOperation(const ProgramOptions& opts) {
  switch (opts.operation) {
    case Operation::CREATE: {
      Archive archive(opts.archive_path);
      return archive.Create(opts.input_files, opts.data_bits,
                            opts.use_global_parity);
    }
    case Operation::LIST: {
      Archive archive(opts.archive_path);
      return archive.List();
    }
    case Operation::EXTRACT: {
      Archive archive(opts.archive_path);

      Archive::RecoveryStats stats;
      Archive::RecoveryStats* statsPtr = nullptr;
      if (opts.recover_errors) {
        statsPtr = &stats;
      }

      ArchiveError err =
          archive.Extract(opts.files_to_extract, opts.recover_errors, statsPtr);
      if (err == ArchiveError::SUCCESS && statsPtr != nullptr) {
        printRecoveryStats(*statsPtr);
      }
      return err;
    }
    case Operation::APPEND: {
      Archive archive(opts.archive_path);
      return archive.Append(opts.input_files);
    }

    case Operation::DELETE: {
      Archive archive(opts.archive_path);
      return archive.DeleteFiles(opts.files_to_delete);
    }

    case Operation::CONCATENATE: {
      Archive archive(opts.archive_path);
      return archive.Concatenate(opts.other_archive_path,
                                 opts.output_archive_path);
    }
    case Operation::UNKNOWN:
    default:
      return ArchiveError::READ_DATA_FAILED;  // что-то нейтральное
  }
}

const char* ArchiveApp::archiveErrorToString(ArchiveError err) {
  switch (err) {
    case ArchiveError::SUCCESS:
      return "SUCCESS";
    case ArchiveError::ARCHIVE_NOT_FOUND:
      return "ARCHIVE_NOT_FOUND";
    case ArchiveError::NO_INPUT_FILES:
      return "NO_INPUT_FILES";
    case ArchiveError::CANNOT_CREATE_ARCHIVE:
      return "CANNOT_CREATE_ARCHIVE";
    case ArchiveError::CANNOT_GET_FILE_SIZE:
      return "CANNOT_GET_FILE_SIZE";
    case ArchiveError::ENCODING_FAILED:
      return "ENCODING_FAILED";
    case ArchiveError::CANNOT_OPEN_TEMP_FILE:
      return "CANNOT_OPEN_TEMP_FILE";
    case ArchiveError::WRITE_DATA_FAILED:
      return "WRITE_DATA_FAILED";
    case ArchiveError::WRITE_TABLE_FAILED:
      return "WRITE_TABLE_FAILED";
    case ArchiveError::READ_DATA_FAILED:
      return "READ_DATA_FAILED";
    case ArchiveError::FILE_NOT_FOUND:
      return "FILE_NOT_FOUND";
    case ArchiveError::DECODING_FAILED:
      return "DECODING_FAILED";
    case ArchiveError::UPDATE_HEADER_FAILED:
      return "UPDATE_HEADER_FAILED";
    default:
      return "UNKNOWN_ERROR";
  }
}

void ArchiveApp::printError(ArchiveError err) {
  if (err == ArchiveError::SUCCESS) return;

  std::cerr << "Операция завершилась с ошибкой: " << archiveErrorToString(err)
            << std::endl;

  switch (err) {
    case ArchiveError::ARCHIVE_NOT_FOUND:
      std::cerr << "Архив не найден или не может быть открыт." << std::endl;
      break;
    case ArchiveError::NO_INPUT_FILES:
      std::cerr << "Не указаны входные файлы." << std::endl;
      break;
    case ArchiveError::CANNOT_CREATE_ARCHIVE:
      std::cerr << "Не удалось создать архивный файл." << std::endl;
      break;
    case ArchiveError::CANNOT_GET_FILE_SIZE:
      std::cerr << "Не удалось получить размер одного из файлов." << std::endl;
      break;
    case ArchiveError::ENCODING_FAILED:
      std::cerr << "Ошибка при кодировании файла кодом Хэмминга." << std::endl;
      break;
    case ArchiveError::CANNOT_OPEN_TEMP_FILE:
      std::cerr << "Не удалось создать/открыть временный файл." << std::endl;
      break;
    case ArchiveError::WRITE_DATA_FAILED:
      std::cerr << "Ошибка при записи данных в архив." << std::endl;
      break;
    case ArchiveError::READ_DATA_FAILED:
      std::cerr << "Ошибка при чтении данных из архива." << std::endl;
      break;
    case ArchiveError::FILE_NOT_FOUND:
      std::cerr << "Один или несколько запрошенных файлов не найдены в архиве."
                << std::endl;
      break;
    case ArchiveError::DECODING_FAILED:
      std::cerr << "Не удалось декодировать данные (неисправимая ошибка)."
                << std::endl;
      break;
    case ArchiveError::UPDATE_HEADER_FAILED:
      std::cerr << "Не удалось обновить заголовок архива." << std::endl;
      break;
    default:
      break;
  }
}

void ArchiveApp::printRecoveryStats(const Archive::RecoveryStats& stats) {
  std::cout << "Статистика восстановления ошибок:" << std::endl;
  std::cout << "  Всего исправленных/обнаруженных ошибок: "
            << stats.total_corrected_errors << std::endl;
  if (!stats.file_errors.empty()) {
    std::cout << "  По файлам:" << std::endl;
    for (const auto& [path, count] : stats.file_errors) {
      std::cout << "    " << path << " : " << count << std::endl;
    }
  }
}

}  // namespace hamarc