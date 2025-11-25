#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace hamarc {

enum class Operation {
  kCreate,
  kList,
  kExtract,
  kAppend,
  kDelete,
  kConcatenate,
  kUnknown
};

struct ProgramOptions {
  Operation operation = Operation::kUnknown;
  std::string archive_path;
  std::vector<std::string> input_files;
  std::vector<std::string> files_to_extract;
  std::vector<std::string> files_to_delete;
  std::string other_archive_path;
  std::string output_archive_path;
  uint8_t data_bits = 8;
  bool use_global_parity = true;
  bool recover_errors = false;
  double error_probability = 0.0;
};

class CommandLineParser {
 public:
  static ProgramOptions Parse(int argc, char* argv[]);

 private:
  static void ShowHelp();

  static void ShowVersion();

  static uint8_t DetermineBlockSize(double probability);

  static void ValidateOptions(const ProgramOptions& options);
};

}  // namespace hamarc