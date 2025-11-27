#include "parser.h"

#include <gtest/gtest.h>

#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <vector>
namespace hamarc {

TEST(ParserTest, BasicCreateOperation) {
  const char* argv[] = {"hamarc",   "-c",        "-f",
                        "test.haf", "file1.txt", "file2.bin"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kCreate);
  EXPECT_EQ(opts.archive_path, "test.haf");
  EXPECT_EQ(opts.input_files.size(), 2);
  EXPECT_EQ(opts.input_files[0], "file1.txt");
  EXPECT_EQ(opts.input_files[1], "file2.bin");
}

TEST(ParserTest, ListOperation) {
  const char* argv[] = {"hamarc", "-l", "-f", "archive.haf"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kList);
  EXPECT_EQ(opts.archive_path, "archive.haf");
}

TEST(ParserTest, ExtractOperation) {
  const char* argv[] = {"hamarc",      "-x",        "-f",
                        "archive.haf", "file1.txt", "file2.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kExtract);
  EXPECT_EQ(opts.archive_path, "archive.haf");
  EXPECT_EQ(opts.files_to_extract.size(), 2);
  EXPECT_EQ(opts.files_to_extract[0], "file1.txt");
  EXPECT_EQ(opts.files_to_extract[1], "file2.txt");
}

TEST(ParserTest, AppendOperation) {
  const char* argv[] = {"hamarc", "-a", "-f", "archive.haf", "newfile.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kAppend);
  EXPECT_EQ(opts.archive_path, "archive.haf");
  EXPECT_EQ(opts.input_files.size(), 1);
  EXPECT_EQ(opts.input_files[0], "newfile.txt");
}

TEST(ParserTest, DeleteOperation) {
  const char* argv[] = {"hamarc", "-d", "-f", "archive.haf", "file1.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kDelete);
  EXPECT_EQ(opts.archive_path, "archive.haf");
  EXPECT_EQ(opts.files_to_delete.size(), 1);
  EXPECT_EQ(opts.files_to_delete[0], "file1.txt");
}

TEST(ParserTest, ConcatenateOperation) {
  const char* argv[] = {"hamarc",    "-A", "-f",          "arch1.haf",
                        "arch2.haf", "-o", "combined.haf"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kConcatenate);
  EXPECT_EQ(opts.archive_path, "arch1.haf");
  EXPECT_EQ(opts.other_archive_path, "arch2.haf");
  EXPECT_EQ(opts.output_archive_path, "combined.haf");
}

TEST(ParserTest, ErrorProbability) {
  const char* argv1[] = {
      "hamarc", "-c", "-f", "test.haf", "--error-probability=0.0", "file.txt"};
  int argc1 = sizeof(argv1) / sizeof(argv1[0]);
  ProgramOptions opts1 =
      CommandLineParser::Parse(argc1, const_cast<char**>(argv1));
  EXPECT_DOUBLE_EQ(opts1.error_probability, 0.0);
  EXPECT_EQ(opts1.data_bits, 32);

  const char* argv2[] = {
      "hamarc",  "-c", "-f", "test.haf", "--error-probability=0.0005",
      "file.txt"};
  int argc2 = sizeof(argv2) / sizeof(argv2[0]);
  ProgramOptions opts2 =
      CommandLineParser::Parse(argc2, const_cast<char**>(argv2));
  EXPECT_DOUBLE_EQ(opts2.error_probability, 0.0005);
  EXPECT_EQ(opts2.data_bits, 32);

  const char* argv3[] = {
      "hamarc",  "-c", "-f", "test.haf", "--error-probability=0.005",
      "file.txt"};
  int argc3 = sizeof(argv3) / sizeof(argv3[0]);
  ProgramOptions opts3 =
      CommandLineParser::Parse(argc3, const_cast<char**>(argv3));
  EXPECT_DOUBLE_EQ(opts3.error_probability, 0.005);
  EXPECT_EQ(opts3.data_bits, 16);

  const char* argv4[] = {
      "hamarc", "-c", "-f", "test.haf", "--error-probability=0.01", "file.txt"};
  int argc4 = sizeof(argv4) / sizeof(argv4[0]);
  ProgramOptions opts4 =
      CommandLineParser::Parse(argc4, const_cast<char**>(argv4));
  EXPECT_DOUBLE_EQ(opts4.error_probability, 0.01);
  EXPECT_EQ(opts4.data_bits, 8);

  const char* argv5[] = {
      "hamarc", "-c", "-f", "test.haf", "--error-probability=0.07", "file.txt"};
  int argc5 = sizeof(argv5) / sizeof(argv5[0]);
  ProgramOptions opts5 =
      CommandLineParser::Parse(argc5, const_cast<char**>(argv5));
  EXPECT_DOUBLE_EQ(opts5.error_probability, 0.07);
  EXPECT_EQ(opts5.data_bits, 4);

  const char* argv6[] = {
      "hamarc", "-c", "-f", "test.haf", "--error-probability=0.5", "file.txt"};
  int argc6 = sizeof(argv6) / sizeof(argv6[0]);
  ProgramOptions opts6 =
      CommandLineParser::Parse(argc6, const_cast<char**>(argv6));
  EXPECT_DOUBLE_EQ(opts6.error_probability, 0.5);
  EXPECT_EQ(opts6.data_bits, 2);
}

TEST(ParserTest, NoGlobalParity) {
  const char* argv[] = {"hamarc",  "-c", "-f", "test.haf", "--no-global-parity",
                        "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_FALSE(opts.use_global_parity);
}

TEST(ParserTest, InvalidArguments) {
  const char* argv[] = {"hamarc", "--unknown-option"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  EXPECT_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)),
               std::invalid_argument);
}

TEST(ParserTest, MissingOperation) {
  const char* argv[] = {"hamarc", "-f", "test.haf"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  EXPECT_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)),
               std::invalid_argument);
}

TEST(ParserTest, MissingArchiveForCreate) {
  const char* argv[] = {"hamarc", "-c", "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  EXPECT_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)),
               std::invalid_argument);
}

TEST(ParserTest, MissingFilesForCreate) {
  const char* argv[] = {"hamarc", "-c", "-f", "test.haf"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  EXPECT_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)),
               std::invalid_argument);
}

TEST(ParserTest, MissingArchiveForList) {
  const char* argv[] = {"hamarc", "-l"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  EXPECT_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)),
               std::invalid_argument);
}

TEST(ParserTest, MissingFilesForDelete) {
  const char* argv[] = {"hamarc", "-d", "-f", "test.haf"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  EXPECT_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)),
               std::invalid_argument);
}

TEST(ParserTest, MissingArchivesForConcatenate) {
  const char* argv[] = {"hamarc",    "-A", "-f",
                        "arch1.haf", "-o", "combined.haf"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  EXPECT_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)),
               std::invalid_argument);
}

TEST(ParserTest, MissingOutputForConcatenate) {
  const char* argv[] = {"hamarc", "-A", "-f", "arch1.haf", "arch2.haf"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  EXPECT_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)),
               std::invalid_argument);
}

TEST(ParserTest, CreateWithMultipleFiles) {
  const char* argv[] = {"hamarc", "-c",     "-f",     "test.haf",
                        "f1.txt", "f2.txt", "f3.txt", "f4.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kCreate);
  EXPECT_EQ(opts.archive_path, "test.haf");
  EXPECT_EQ(opts.input_files.size(), 4);
  EXPECT_EQ(opts.input_files[0], "f1.txt");
  EXPECT_EQ(opts.input_files[3], "f4.txt");
}

TEST(ParserTest, ExtractAllFiles) {
  const char* argv[] = {"hamarc", "-x", "-f", "archive.haf"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kExtract);
  EXPECT_EQ(opts.archive_path, "archive.haf");
  EXPECT_TRUE(opts.files_to_extract.empty());
}

TEST(ParserTest, DeleteMultipleFiles) {
  const char* argv[] = {"hamarc", "-d",     "-f",    "archive.haf",
                        "f1.txt", "f2.txt", "f3.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kDelete);
  EXPECT_EQ(opts.archive_path, "archive.haf");
  EXPECT_EQ(opts.files_to_delete.size(), 3);
}

TEST(ParserTest, AppendMultipleFiles) {
  const char* argv[] = {"hamarc",   "-a",       "-f",      "archive.haf",
                        "new1.txt", "new2.txt", "new3.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kAppend);
  EXPECT_EQ(opts.archive_path, "archive.haf");
  EXPECT_EQ(opts.input_files.size(), 3);
}

TEST(ParserTest, ErrorProbabilityZero) {
  const char* argv[] = {
      "hamarc", "-c", "-f", "test.haf", "--error-probability=0", "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_DOUBLE_EQ(opts.error_probability, 0.0);
  EXPECT_EQ(opts.data_bits, 32);
}

TEST(ParserTest, ErrorProbabilityVerySmall) {
  const char* argv[] = {
      "hamarc",  "-c", "-f", "test.haf", "--error-probability=0.0001",
      "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_DOUBLE_EQ(opts.error_probability, 0.0001);
  EXPECT_EQ(opts.data_bits, 32);
}

TEST(ParserTest, ErrorProbabilityBoundary2) {
  const char* argv[] = {
      "hamarc",  "-c", "-f", "test.haf", "--error-probability=0.004",
      "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_DOUBLE_EQ(opts.error_probability, 0.004);
  EXPECT_EQ(opts.data_bits, 16);
}

TEST(ParserTest, ErrorProbabilityBoundary4) {
  const char* argv[] = {
      "hamarc", "-c", "-f", "test.haf", "--error-probability=0.06", "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_DOUBLE_EQ(opts.error_probability, 0.06);
  EXPECT_EQ(opts.data_bits, 4);
}

TEST(ParserTest, ErrorProbabilityBoundary5) {
  const char* argv[] = {
      "hamarc", "-c", "-f", "test.haf", "--error-probability=0.49", "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_DOUBLE_EQ(opts.error_probability, 0.49);
  EXPECT_EQ(opts.data_bits, 2);
}

TEST(ParserTest, ErrorProbabilityMax) {
  const char* argv[] = {
      "hamarc", "-c", "-f", "test.haf", "--error-probability=1.0", "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_DOUBLE_EQ(opts.error_probability, 1.0);
  EXPECT_EQ(opts.data_bits, 2);
}

TEST(ParserTest, NoGlobalParityWithErrorProbability) {
  const char* argv[] = {"hamarc",
                        "-c",
                        "-f",
                        "test.haf",
                        "--no-global-parity",
                        "--error-probability=0.01",
                        "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kCreate);
  EXPECT_FALSE(opts.use_global_parity);
  EXPECT_DOUBLE_EQ(opts.error_probability, 0.01);
}

TEST(ParserTest, LongArchivePath) {
  const char* argv[] = {"hamarc", "-c", "-f",
                        "very/long/path/to/archive/file name with spaces.haf",
                        "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kCreate);
  EXPECT_EQ(opts.archive_path,
            "very/long/path/to/archive/file name with spaces.haf");
}

TEST(ParserTest, FilesWithSpaces) {
  const char* argv[] = {
      "hamarc",          "-c", "-f", "test.haf", "file with spaces.txt",
      "another file.bin"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kCreate);
  EXPECT_EQ(opts.input_files[0], "file with spaces.txt");
  EXPECT_EQ(opts.input_files[1], "another file.bin");
}

TEST(ParserTest, MixedFileTypes) {
  const char* argv[] = {"hamarc",   "-c",        "-f",       "test.haf",
                        "file.txt", "image.png", "data.bin", "script.sh"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kCreate);
  EXPECT_EQ(opts.input_files.size(), 4);
}

TEST(ParserTest, OperationAsLastArgument) {
  const char* argv[] = {"hamarc", "-f", "test.haf", "file.txt", "-c"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kCreate);
  EXPECT_EQ(opts.archive_path, "test.haf");
  EXPECT_EQ(opts.input_files[0], "file.txt");
}

TEST(ParserTest, ArchivePathAfterFiles) {
  const char* argv[] = {"hamarc",    "-c", "file1.txt",
                        "file2.txt", "-f", "test.haf"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kCreate);
  EXPECT_EQ(opts.archive_path, "test.haf");
  EXPECT_EQ(opts.input_files.size(), 2);
}

TEST(ParserTest, MultipleOperationsLastWins) {
  const char* argv[] = {"hamarc", "-c", "-l", "-f", "test.haf"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kList);
  EXPECT_EQ(opts.archive_path, "test.haf");
}

TEST(ParserTest, ErrorProbabilityWithExtract) {
  const char* argv[] = {
      "hamarc",  "-x", "-f", "archive.haf", "--error-probability=0.01",
      "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kExtract);
  EXPECT_DOUBLE_EQ(opts.error_probability, 0.01);
}

TEST(ParserTest, ErrorProbabilityWithList) {
  const char* argv[] = {"hamarc", "-l", "-f", "archive.haf",
                        "--error-probability=0.01"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kList);
  EXPECT_DOUBLE_EQ(opts.error_probability, 0.01);
}

TEST(ParserTest, DefaultValues) {
  const char* argv[] = {"hamarc", "-c", "-f", "test.haf", "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kCreate);
  EXPECT_TRUE(opts.use_global_parity);
  EXPECT_FALSE(opts.recover_errors);
  EXPECT_DOUBLE_EQ(opts.error_probability, 0.0);
}

TEST(ParserTest, EmptyFileList) {
  const char* argv[] = {"hamarc", "-c", "-f", "test.haf"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  EXPECT_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)),
               std::invalid_argument);
}

TEST(ParserTest, InvalidErrorProbabilityNegative) {
  const char* argv[] = {
      "hamarc", "-c", "-f", "test.haf", "--error-probability=-0.1", "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  EXPECT_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)),
               std::invalid_argument);
}

TEST(ParserTest, InvalidErrorProbabilityTooLarge) {
  const char* argv[] = {
      "hamarc", "-c", "-f", "test.haf", "--error-probability=1.1", "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  EXPECT_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)),
               std::invalid_argument);
}

TEST(ParserTest, InvalidErrorProbabilityFormat) {
  const char* argv[] = {
      "hamarc", "-c", "-f", "test.haf", "--error-probability=abc", "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  EXPECT_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)),
               std::invalid_argument);
}

TEST(ParserTest, DuplicateArchiveOption) {
  const char* argv[] = {"hamarc", "-c",        "-f",      "test1.haf",
                        "-f",     "test2.haf", "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.archive_path, "test2.haf");
}

TEST(ParserTest, DuplicateErrorProbability) {
  const char* argv[] = {"hamarc",
                        "-c",
                        "-f",
                        "test.haf",
                        "--error-probability=0.01",
                        "--error-probability=0.05",
                        "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_DOUBLE_EQ(opts.error_probability, 0.05);
}

TEST(ParserTest, DuplicateNoGlobalParity) {
  const char* argv[] = {"hamarc",
                        "-c",
                        "-f",
                        "test.haf",
                        "--no-global-parity",
                        "--no-global-parity",
                        "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_FALSE(opts.use_global_parity);
}

TEST(ParserTest, MixedGlobalParityFlags) {
  const char* argv[] = {"hamarc",
                        "-c",
                        "-f",
                        "test.haf",
                        "--no-global-parity",
                        "--error-probability=0.01",
                        "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_FALSE(opts.use_global_parity);
  EXPECT_DOUBLE_EQ(opts.error_probability, 0.01);
}

TEST(ParserTest, OnlyHelpFlag) {
  const char* argv[] = {"hamarc", "--help"};
  int argc = sizeof(argv) / sizeof(argv[0]);
  EXPECT_NO_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)));
}

TEST(ParserTest, OnlyVersionFlag) {
  const char* argv[] = {"hamarc", "--version"};
  int argc = sizeof(argv) / sizeof(argv[0]);
  EXPECT_NO_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)));
}

TEST(ParserTest, HelpWithOtherOptions) {
  const char* argv[] = {"hamarc", "--help", "-c", "-f", "test.haf"};
  int argc = sizeof(argv) / sizeof(argv[0]);
  EXPECT_NO_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)));
}

TEST(ParserTest, ComplexConcatenate) {
  const char* argv[] = {"hamarc",    "-A",        "-f", "arch1.haf",
                        "arch2.haf", "arch3.haf", "-o", "combined.haf"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kConcatenate);
  EXPECT_EQ(opts.archive_path, "arch1.haf");
  EXPECT_EQ(opts.other_archive_path, "arch2.haf");
  EXPECT_EQ(opts.output_archive_path, "combined.haf");
}

TEST(ParserTest, ExtractSpecificFilesWithSpaces) {
  const char* argv[] = {"hamarc",      "-x",           "-f",
                        "archive.haf", "file one.txt", "file two.bin"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kExtract);
  EXPECT_EQ(opts.files_to_extract[0], "file one.txt");
  EXPECT_EQ(opts.files_to_extract[1], "file two.bin");
}

TEST(ParserTest, DeleteFilesWithSpecialChars) {
  const char* argv[] = {
      "hamarc",         "-d", "-f", "archive.haf", "file-v1.2.3.txt",
      "data@backup.bin"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kDelete);
  EXPECT_EQ(opts.files_to_delete[0], "file-v1.2.3.txt");
  EXPECT_EQ(opts.files_to_delete[1], "data@backup.bin");
}

TEST(ParserTest, AllOptionsCombined) {
  const char* argv[] = {"hamarc",
                        "-c",
                        "-f",
                        "test.haf",
                        "--no-global-parity",
                        "--error-probability=0.01",
                        "f1.txt",
                        "f2.txt",
                        "f3.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_EQ(opts.operation, Operation::kCreate);
  EXPECT_EQ(opts.archive_path, "test.haf");
  EXPECT_FALSE(opts.use_global_parity);
  EXPECT_DOUBLE_EQ(opts.error_probability, 0.01);
  EXPECT_EQ(opts.input_files.size(), 3);
  EXPECT_EQ(opts.data_bits, 8);
}

TEST(ParserTest, ErrorProbabilityPrecision) {
  const char* argv[] = {
      "hamarc",  "-c", "-f", "test.haf", "--error-probability=0.123456",
      "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));

  EXPECT_DOUBLE_EQ(opts.error_probability, 0.123456);
}

TEST(ParserTest, MultipleArchiveOperations) {
  const char* argv[] = {"hamarc", "-c", "-f", "create.haf", "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions opts1 =
      CommandLineParser::Parse(argc, const_cast<char**>(argv));
  EXPECT_EQ(opts1.operation, Operation::kCreate);

  const char* argv2[] = {"hamarc", "-l", "-f", "create.haf"};
  int argc2 = sizeof(argv2) / sizeof(argv2[0]);

  ProgramOptions opts2 =
      CommandLineParser::Parse(argc2, const_cast<char**>(argv2));
  EXPECT_EQ(opts2.operation, Operation::kList);
}

TEST(ParserTest, OrderIndependenceBasic) {
  const char* argv1[] = {"hamarc", "-c", "-f", "test.haf", "file.txt"};
  const char* argv2[] = {"hamarc", "-f", "test.haf", "-c", "file.txt"};
  const char* argv3[] = {"hamarc", "file.txt", "-c", "-f", "test.haf"};

  int argc = sizeof(argv1) / sizeof(argv1[0]);

  ProgramOptions opts1 =
      CommandLineParser::Parse(argc, const_cast<char**>(argv1));
  ProgramOptions opts2 =
      CommandLineParser::Parse(argc, const_cast<char**>(argv2));
  ProgramOptions opts3 =
      CommandLineParser::Parse(argc, const_cast<char**>(argv3));

  EXPECT_EQ(opts1.operation, opts2.operation);
  EXPECT_EQ(opts2.operation, opts3.operation);
  EXPECT_EQ(opts1.archive_path, opts2.archive_path);
  EXPECT_EQ(opts2.archive_path, opts3.archive_path);
  EXPECT_EQ(opts1.input_files.size(), opts2.input_files.size());
  EXPECT_EQ(opts2.input_files.size(), opts3.input_files.size());
}

TEST(ParserTest, EmptyArguments) {
  const char* argv[] = {"hamarc"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  EXPECT_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)),
               std::invalid_argument);
}

TEST(ParserTest, SingleArgument) {
  const char* argv[] = {"hamarc", "file.txt"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  EXPECT_THROW(CommandLineParser::Parse(argc, const_cast<char**>(argv)),
               std::invalid_argument);
}

}  // namespace hamarc
