#pragma once

#include "archive.h"
#include "parser.h"

namespace hamarc {

class ArchiveApp {
 public:
  static int Run(int argc, char* argv[]);

 private:
  static int RunWithOptions(const ProgramOptions& opts);

  static ArchiveError ExecuteOperation(const ProgramOptions& opts);

  static void PrintError(ArchiveError err);

  static void PrintRecoveryStats(const Archive::RecoveryStats& stats);

  static const char* ArchiveErrorToString(ArchiveError err);
};
}  // namespace hamarc