#pragma once

#include "archive.h"
#include "parser.h"

namespace hamarc {

class ArchiveApp {
 public:
  /// Точка входа для приложения: парсит аргументы и выполняет операцию.
  static int run(int argc, char* argv[]);

 private:
  /// Внутренний запуск по уже распарсенным опциям.
  static int runWithOptions(const ProgramOptions& opts);

  /// Выполнить конкретную операцию и вернуть ArchiveError.
  static ArchiveError executeOperation(const ProgramOptions& opts);

  /// Печать человекочитаемого сообщения об ошибке.
  static void printError(ArchiveError err);

  /// Печать статистики восстановления ошибок (для Extract / CheckArchive).
  static void printRecoveryStats(const Archive::RecoveryStats& stats);

  /// Преобразование ArchiveError в строку (без вывода).
  static const char* archiveErrorToString(ArchiveError err);
};
}  // namespace hamarc