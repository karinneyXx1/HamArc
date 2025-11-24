#pragma once
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace hamarc {

enum class ArchiveError {
  SUCCESS = 0,
  ARCHIVE_NOT_FOUND,
  NO_INPUT_FILES,
  CANNOT_CREATE_ARCHIVE,
  CANNOT_CREATE_OUTPUT_FILE,
  CANNOT_CREATE_TEMP_FILE,
  CANNOT_GET_FILE_SIZE,
  ENCODING_FAILED,
  CANNOT_OPEN_TEMP_FILE,
  WRITE_DATA_FAILED,
  WRITE_TABLE_FAILED,
  READ_DATA_FAILED,
  FILE_NOT_FOUND,
  DECODING_FAILED,
  UPDATE_HEADER_FAILED
};

struct HafEntry {
  std::string file_path;
  size_t file_size = 0;
  size_t file_data_offset = 0;
  size_t encoded_file_size = 0;
  uint8_t last_block_data_bits;  // 1..k, сколько бит настоящих
};

struct HafHeader {
  uint32_t version = 1;
  size_t file_count = 0;
  uint8_t hamming_data_bits = 8;
  bool hamming_use_global_parity = true;
};

class Archive {
 public:
  explicit Archive(const std::string& path) : archive_path_(path) {}
  struct RecoveryStats {
    size_t total_corrected_errors = 0;
    std::vector<std::pair<std::string, size_t>> file_errors;
  };
  ArchiveError Create(const std::vector<std::string>& input_files,
                      uint8_t data_bits = 8, bool use_global_parity = true);
  ArchiveError Append(const std::vector<std::string>& files_to_append);
  ArchiveError List() const;
  ArchiveError Extract(const std::vector<std::string>& files_to_extract = {},
                       bool recover_errors = false,
                       RecoveryStats* recovery_stats = nullptr);
  ArchiveError DeleteFiles(const std::vector<std::string>& files_to_delete);
  ArchiveError Concatenate(const std::string& right_archive_path,
                           const std::string& output_archive_path);

  // ArchiveError RecoverArchive(RecoveryStats* recovery_stats);
  ArchiveError CheckArchive(RecoveryStats* stats = nullptr);

 private:
  std::string archive_path_;
  uint8_t current_data_bits_ = 8;
  bool current_use_global_parity_ = true;
};

}  // namespace hamarc
