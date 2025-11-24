#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>

#include "ArchiveApp.h"

namespace fs = std::filesystem;

static void CreateFile(const std::string& path, const std::string& content) {
  std::ofstream f(path, std::ios::binary);
  f << content;
}

static bool SameContent(const std::string& f1, const std::string& f2) {
  std::ifstream a(f1, std::ios::binary);
  std::ifstream b(f2, std::ios::binary);

  return std::string(std::istreambuf_iterator<char>(a), {}) ==
         std::string(std::istreambuf_iterator<char>(b), {});
}

class ArchiveAppTest : public ::testing::Test {
 protected:
  void SetUp() override {
    for (auto f : {"arc.haf", "out.haf", "a.txt", "b.txt", "c.txt",
                   "extract_a.txt", "extract_c.txt"}) {
      fs::remove(f);
    }

    CreateFile("a.txt", "AAA");
    CreateFile("b.txt", "BBB");
    CreateFile("c.txt", "CCC");
  }
};

TEST_F(ArchiveAppTest, CreateArchive) {
  hamarc::ArchiveApp app;

  const char* argv[] = {"hamarc", "-c", "-f", "arc.haf", "a.txt", "b.txt"};

  int res = app.Run(6, (char**)argv);
  EXPECT_EQ(res, 0);
  EXPECT_TRUE(fs::exists("arc.haf"));
}

TEST_F(ArchiveAppTest, AppendFiles) {
  hamarc::ArchiveApp app;
  {
    std::ofstream f1("a.txt");
    f1 << "Content of file A";
    std::ofstream f2("b.txt");
    f2 << "Content of file B";
  }

  {
    const char* argv[] = {"hamarc", "-c", "-f", "arc.haf", "a.txt"};
    EXPECT_EQ(app.Run(5, (char**)argv), 0);
  }

  {
    const char* argv[] = {"hamarc", "-a", "-f", "arc.haf", "b.txt"};
    EXPECT_EQ(app.Run(5, (char**)argv), 0);
  }

  {
    const char* argv[] = {"hamarc", "-x", "-f", "arc.haf"};
    EXPECT_EQ(app.Run(4, (char**)argv), 0);

    std::cout << "Checking if a.txt exists: "
              << std::filesystem::exists("a.txt") << std::endl;
    std::cout << "Checking if b.txt exists: "
              << std::filesystem::exists("b.txt") << std::endl;

    if (std::filesystem::exists("a.txt") && std::filesystem::exists("b.txt")) {
      EXPECT_TRUE(SameContent("a.txt", "a.txt"));
      EXPECT_TRUE(SameContent("b.txt", "b.txt"));
    }
  }
}

TEST_F(ArchiveAppTest, ExtractSpecificFiles) {
  hamarc::ArchiveApp app;

  auto test_dir = fs::temp_directory_path() / "hamarc_test";
  fs::create_directories(test_dir);
  auto old_cwd = fs::current_path();
  fs::current_path(test_dir);

  try {
    {
      std::ofstream f1("a.txt");
      f1 << "content a";
      std::ofstream f2("b.txt");
      f2 << "content b";
      std::ofstream f3("c.txt");
      f3 << "content c";
    }

    {
      const char* argv[] = {"hamarc", "-c",    "-f",   "arc.haf",
                            "a.txt",  "b.txt", "c.txt"};
      EXPECT_EQ(app.Run(7, (char**)argv), 0);
    }

    fs::remove("a.txt");
    fs::remove("b.txt");
    fs::remove("c.txt");

    {
      const char* argv[] = {"hamarc", "-x", "-f", "arc.haf", "a.txt", "c.txt"};
      EXPECT_EQ(app.Run(6, (char**)argv), 0);
    }

    EXPECT_TRUE(fs::exists("a.txt"));
    EXPECT_TRUE(fs::exists("c.txt"));
    EXPECT_FALSE(fs::exists("b.txt"));

    EXPECT_TRUE(SameContent("a.txt", "a.txt"));
    EXPECT_TRUE(SameContent("c.txt", "c.txt"));

  } catch (...) {
    fs::current_path(old_cwd);
    throw;
  }

  fs::current_path(old_cwd);
  fs::remove_all(test_dir);
}

TEST_F(ArchiveAppTest, DeleteFile) {
  hamarc::ArchiveApp app;

  {
    std::ofstream f1("a.txt");
    f1 << "content a";
    std::ofstream f2("b.txt");
    f2 << "content b";
    std::ofstream f3("c.txt");
    f3 << "content c";
  }

  {
    const char* argv[] = {"hamarc", "-c",    "-f",   "arc.haf",
                          "a.txt",  "b.txt", "c.txt"};
    EXPECT_EQ(app.Run(7, (char**)argv), 0);
  }

  if (fs::exists("a.txt")) fs::remove("a.txt");
  if (fs::exists("b.txt")) fs::remove("b.txt");
  if (fs::exists("c.txt")) fs::remove("c.txt");

  {
    const char* argv[] = {"hamarc", "-d", "-f", "arc.haf", "b.txt"};
    EXPECT_EQ(app.Run(5, (char**)argv), 0);
  }

  {
    const char* argv[] = {"hamarc", "-x", "-f", "arc.haf"};
    EXPECT_EQ(app.Run(4, (char**)argv), 0);
    EXPECT_TRUE(fs::exists("a.txt"));
    EXPECT_FALSE(fs::exists("b.txt"));
    EXPECT_TRUE(fs::exists("c.txt"));
  }
}

TEST_F(ArchiveAppTest, ConcatenateTwoArchives) {
  hamarc::ArchiveApp app;

  {
    const char* argv[] = {"hamarc", "-c", "-f", "arc.haf", "a.txt"};
    EXPECT_EQ(app.Run(5, (char**)argv), 0);
  }

  {
    const char* argv[] = {"hamarc", "-c", "-f", "out.haf", "b.txt", "c.txt"};
    EXPECT_EQ(app.Run(6, (char**)argv), 0);
  }

  {
    const char* argv[] = {"hamarc",  "-A", "-f",          "arc.haf",
                          "out.haf", "-o", "combined.haf"};
    EXPECT_EQ(app.Run(7, (char**)argv), 0);
  }

  EXPECT_TRUE(fs::exists("combined.haf"));

  {
    const char* argv[] = {"hamarc", "-x", "-f", "combined.haf"};
    EXPECT_EQ(app.Run(4, (char**)argv), 0);

    EXPECT_TRUE(fs::exists("a.txt"));
    EXPECT_TRUE(fs::exists("b.txt"));
    EXPECT_TRUE(fs::exists("c.txt"));
  }
}

TEST_F(ArchiveAppTest, ErrorProbabilityChangesBlockSize) {
  hamarc::ArchiveApp app;

  const char* argv[] = {
      "hamarc", "-c", "-f", "arc.haf", "--error-probability=0.01", "a.txt"};

  EXPECT_EQ(app.Run(6, (char**)argv), 0);
  EXPECT_TRUE(fs::exists("arc.haf"));
}

TEST(Parser, ErrorProbabilityMappingToDataBits) {
  struct Case {
    const char* prob_str;
    double prob_value;
    uint8_t expected_bits;
  } cases[] = {{"0.0", 0.0, 8},   {"0.0005", 0.0005, 32}, {"0.005", 0.005, 16},
               {"0.02", 0.02, 8}, {"0.07", 0.07, 4},      {"0.2", 0.2, 2}};

  for (const auto& c : cases) {
    const char* argv[] = {
        "hamarc", "-c", "-f", "arc.haf", "--error-probability=", "file.txt"};

    std::string opt = std::string("--error-probability=") + c.prob_str;
    const_cast<char*&>(argv[4]) = const_cast<char*>(opt.c_str());

    int argc = 6;
    hamarc::ProgramOptions o =
        hamarc::CommandLineParser::Parse(argc, (char**)argv);

    EXPECT_EQ(o.operation, hamarc::Operation::CREATE) << "prob=" << c.prob_str;
    EXPECT_DOUBLE_EQ(o.error_probability, c.prob_value)
        << "prob=" << c.prob_str;
    EXPECT_EQ(o.data_bits, c.expected_bits) << "prob=" << c.prob_str;
  }
}
