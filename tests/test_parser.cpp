#include <gtest/gtest.h>

#include "parser.h"

using namespace hamarc;

TEST(Parser, CreateBasic) {
  const char* argv[] = {"hamarc", "-c", "-f", "arc.haf", "a.txt", "b.bin"};
  int argc = sizeof(argv) / sizeof(argv[0]);

  ProgramOptions o = CommandLineParser::parse(argc, (char**)argv);

  EXPECT_EQ(o.operation, Operation::CREATE);
  EXPECT_EQ(o.archive_path, "arc.haf");
  ASSERT_EQ(o.input_files.size(), 2);
  EXPECT_EQ(o.input_files[0], "a.txt");
  EXPECT_EQ(o.input_files[1], "b.bin");
  EXPECT_EQ(o.data_bits, 8);
  EXPECT_TRUE(o.use_global_parity);
}

// TEST(Parser, ExtractSpecificFiles) {
//   const char* argv[] = {"hamarc", "-x", "-f", "arc.haf", "a.txt", "b.bin"};
//   int argc = 6;

//   ProgramOptions o = CommandLineParser::parse(argc, (char**)argv);

//   EXPECT_EQ(o.operation, Operation::EXTRACT);
//   EXPECT_EQ(o.archive_path, "arc.haf");
//   ASSERT_EQ(o.files_to_extract.size(), 2);
//   EXPECT_EQ(o.files_to_extract[0], "a.txt");
//   EXPECT_EQ(o.files_to_extract[1], "b.bin");
// }

TEST(Parser, AppendFiles) {
  const char* argv[] = {"hamarc", "-a", "-f", "arc.haf", "new.txt", "new.bin"};
  int argc = 6;

  ProgramOptions o = CommandLineParser::parse(argc, (char**)argv);

  EXPECT_EQ(o.operation, Operation::APPEND);
  EXPECT_EQ(o.archive_path, "arc.haf");
  ASSERT_EQ(o.input_files.size(), 2);
  EXPECT_EQ(o.input_files[0], "new.txt");
  EXPECT_EQ(o.input_files[1], "new.bin");
}

TEST(Parser, DeleteFiles) {
  const char* argv[] = {"hamarc", "-d", "-f", "arc.haf", "a.txt", "b.bin"};
  int argc = 6;

  ProgramOptions o = CommandLineParser::parse(argc, (char**)argv);

  EXPECT_EQ(o.operation, Operation::DELETE);
  ASSERT_EQ(o.files_to_delete.size(), 2);
}

TEST(Parser, Concatenate) {
  const char* argv[] = {"hamarc",    "-A", "-f",        "left.haf",
                        "right.haf", "-o", "merged.haf"};
  int argc = 7;

  ProgramOptions o = CommandLineParser::parse(argc, (char**)argv);

  EXPECT_EQ(o.operation, Operation::CONCATENATE);
  EXPECT_EQ(o.archive_path, "left.haf");
  EXPECT_EQ(o.other_archive_path, "right.haf");
  EXPECT_EQ(o.output_archive_path, "merged.haf");
}

TEST(Parser, DataBits) {
  const char* argv[] = {"hamarc",         "-c",   "-f", "arc.haf",
                        "--data-bits=13", "a.txt"};
  int argc = 6;

  ProgramOptions o = CommandLineParser::parse(argc, (char**)argv);

  EXPECT_EQ(o.data_bits, 13);
}

TEST(Parser, ErrorProbabilityAutoSize) {
  const char* argv[] = {
      "hamarc", "-c", "-f", "arc.haf", "--error-probability=0.02", "x.txt"};
  int argc = 6;

  ProgramOptions o = CommandLineParser::parse(argc, (char**)argv);

  // probability = 0.02 → block size = 8 (из твоей таблицы)
  EXPECT_EQ(o.data_bits, 8);
}

TEST(Parser, DisableGlobalParity) {
  const char* argv[] = {"hamarc", "-c", "-f", "arc.haf", "--no-global-parity",
                        "a.txt"};
  int argc = 6;

  ProgramOptions o = CommandLineParser::parse(argc, (char**)argv);

  EXPECT_FALSE(o.use_global_parity);
}

TEST(Parser, RecoverErrors) {
  const char* argv[] = {"hamarc", "-x", "-f", "arc.haf", "--recover-errors"};
  int argc = 5;

  ProgramOptions o = CommandLineParser::parse(argc, (char**)argv);

  EXPECT_TRUE(o.recover_errors);
}

TEST(Parser, UnknownArgument) {
  const char* argv[] = {"hamarc",  "-c",        "-f",
                        "arc.haf", "--unknown", "file.txt"};
  int argc = 6;

  EXPECT_THROW(CommandLineParser::parse(argc, (char**)argv),
               std::invalid_argument);
}

TEST(Parser, MissingFileInCreate) {
  const char* argv[] = {"hamarc", "-c"};
  int argc = 2;

  EXPECT_THROW(CommandLineParser::parse(argc, (char**)argv),
               std::invalid_argument);
}

TEST(Parser, MissingFilesInDelete) {
  const char* argv[] = {"hamarc", "-d", "-f", "arc.haf"};
  int argc = 4;

  EXPECT_THROW(CommandLineParser::parse(argc, (char**)argv),
               std::invalid_argument);
}

TEST(Parser, MissingOutputInConcatenate) {
  const char* argv[] = {"hamarc", "-A", "-f", "left.haf", "right.haf"};
  int argc = 5;

  EXPECT_THROW(CommandLineParser::parse(argc, (char**)argv),
               std::invalid_argument);
}
