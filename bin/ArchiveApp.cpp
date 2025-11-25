#include "ArchiveApp.h"

#include <exception>
#include <iostream>

#include "archive.h"
#include "parser.h"

namespace hamarc {

int ArchiveApp::Run(int argc, char* argv[]) {
  try {
    ProgramOptions opts = CommandLineParser::Parse(argc, argv);
    return RunWithOptions(opts);
  } catch (const std::exception& ex) {
    std::cerr << "Ошибка: " << ex.what() << std::endl;
    return 1;
  } catch (...) {
    std::cerr << "Неизвестная ошибка." << std::endl;
    return 1;
  }
}

int ArchiveApp::RunWithOptions(const ProgramOptions& opts) {
  ArchiveError err = ExecuteOperation(opts);
  if (err != ArchiveError::kSuccess) {
    PrintError(err);
    return 2;
  }
  return 0;
}

ArchiveError ArchiveApp::ExecuteOperation(const ProgramOptions& opts) {
  switch (opts.operation) {
    case Operation::kCreate: {
      Archive archive(opts.archive_path);
      return archive.Create(opts.input_files, opts.data_bits,
                            opts.use_global_parity);
    }
    case Operation::kList: {
      Archive archive(opts.archive_path);
      return archive.List();
    }
    case Operation::kExtract: {
      Archive archive(opts.archive_path);

      Archive::RecoveryStats stats;
      Archive::RecoveryStats* stats_ptr = nullptr;
      if (opts.recover_errors) {
        stats_ptr = &stats;
      }

      ArchiveError err = archive.Extract(opts.files_to_extract,
                                         opts.recover_errors, stats_ptr);
      if (err == ArchiveError::kSuccess && stats_ptr != nullptr) {
        PrintRecoveryStats(*stats_ptr);
      }
      return err;
    }
    case Operation::kAppend: {
      Archive archive(opts.archive_path);
      return archive.Append(opts.input_files);
    }

    case Operation::kDelete: {
      Archive archive(opts.archive_path);
      return archive.DeleteFiles(opts.files_to_delete);
    }

    case Operation::kConcatenate: {
      Archive archive(opts.archive_path);
      return archive.Concatenate(opts.other_archive_path,
                                 opts.output_archive_path);
    }
    case Operation::kUnknown:
    default:
      return ArchiveError::kReadDataFailed;
  }
}

const char* ArchiveApp::ArchiveErrorToString(ArchiveError err) {
  switch (err) {
    case ArchiveError::kSuccess:
      return "SUCCESS";
    case ArchiveError::kArchiveNotFound:
      return "ARCHIVE_NOT_FOUND";
    case ArchiveError::kNoInputFiles:
      return "NO_INPUT_FILES";
    case ArchiveError::kCannotCreateArchive:
      return "CANNOT_CREATE_ARCHIVE";
    case ArchiveError::kCannotGetFileSize:
      return "CANNOT_GET_FILE_SIZE";
    case ArchiveError::kEncodingFailed:
      return "ENCODING_FAILED";
    case ArchiveError::kCannotOpenTempFile:
      return "CANNOT_OPEN_TEMP_FILE";
    case ArchiveError::kWriteDataFailed:
      return "WRITE_DATA_FAILED";
    case ArchiveError::kWriteTableFailed:
      return "WRITE_TABLE_FAILED";
    case ArchiveError::kReadDataFailed:
      return "READ_DATA_FAILED";
    case ArchiveError::kFileNotFound:
      return "FILE_NOT_FOUND";
    case ArchiveError::kDecodingFailed:
      return "DECODING_FAILED";
    case ArchiveError::kUpdateHeaderFailed:
      return "UPDATE_HEADER_FAILED";
    default:
      return "UNKNOWN_ERROR";
  }
}

void ArchiveApp::PrintError(ArchiveError err) {
  if (err == ArchiveError::kSuccess) return;

  std::cerr << "Операция завершилась с ошибкой: " << ArchiveErrorToString(err)
            << std::endl;

  switch (err) {
    case ArchiveError::kArchiveNotFound:
      std::cerr << "Архив не найден или не может быть открыт." << std::endl;
      break;
    case ArchiveError::kNoInputFiles:
      std::cerr << "Не указаны входные файлы." << std::endl;
      break;
    case ArchiveError::kCannotCreateArchive:
      std::cerr << "Не удалось создать архивный файл." << std::endl;
      break;
    case ArchiveError::kCannotGetFileSize:
      std::cerr << "Не удалось получить размер одного из файлов." << std::endl;
      break;
    case ArchiveError::kEncodingFailed:
      std::cerr << "Ошибка при кодировании файла кодом Хэмминга." << std::endl;
      break;
    case ArchiveError::kCannotOpenTempFile:
      std::cerr << "Не удалось создать/открыть временный файл." << std::endl;
      break;
    case ArchiveError::kWriteDataFailed:
      std::cerr << "Ошибка при записи данных в архив." << std::endl;
      break;
    case ArchiveError::kReadDataFailed:
      std::cerr << "Ошибка при чтении данных из архива." << std::endl;
      break;
    case ArchiveError::kFileNotFound:
      std::cerr << "Один или несколько запрошенных файлов не найдены в архиве."
                << std::endl;
      break;
    case ArchiveError::kDecodingFailed:
      std::cerr << "Не удалось декодировать данные (неисправимая ошибка)."
                << std::endl;
      break;
    case ArchiveError::kUpdateHeaderFailed:
      std::cerr << "Не удалось обновить заголовок архива." << std::endl;
      break;
    default:
      break;
  }
}

void ArchiveApp::PrintRecoveryStats(const Archive::RecoveryStats& stats) {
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