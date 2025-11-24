#pragma once

#include <fstream>
#include <string>
#include <vector>

#include "HammingEncoder.h"
#include "archive.h"

namespace hamarc {
namespace util {
bool GetFileSize(const std::string& path, size_t& size);
bool WriteFileHeader(std::ofstream& archive_file, const HafEntry& current_file);
bool ReadFileHeader(std::ifstream& archive_file, HafEntry& entry);
ArchiveError ProcessSingleFile(const std::string& current_file_path,
                               std::ofstream& archive_file,
                               size_t& current_data_offset,
                               HafEntry& output_entry, uint8_t data_bits = 8,
                               bool use_global_parity = true);
ArchiveError ExtractSingleFile(std::ifstream& archive_file,
                               const HafEntry& entry, uint8_t data_bits,
                               bool use_global_parity, bool recover_errors,
                               Archive::RecoveryStats* recovery_stats);
ArchiveError CopyFileBetweenArchives(const HafEntry& entry,
                                     std::ifstream& input_archive,
                                     std::ofstream& output_archive,
                                     size_t& current_data_offset);

ArchiveError ReencodeSingleFile(const HafEntry& entry,
                                std::ifstream& source_archive,
                                HammingEncoder& source_encoder,
                                HammingEncoder& target_encoder,
                                std::ofstream& output_archive,
                                size_t& current_data_offset);
}  // namespace util
}  // namespace hamarc