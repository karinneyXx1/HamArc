#include "parser.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iostream>
#include <sstream>
#include <string>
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

}  // namespace hamarc