include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/releases/download/v1.16.0/googletest-1.16.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP ON
    FIND_PACKAGE_ARGS NAMES GTest
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)
include_directories(${CMAKE_SOURCE_DIR}/bin)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../bin)

add_executable(
    hamarc_tests
    ../bin/BitStream.cpp
    ../bin/archive.cpp
    ../bin/util.cpp   
    ../bin/HammingEncoder.cpp
    ../bin/util.cpp   
    ../bin/parser.cpp  
     ../bin/ArchiveApp.cpp  
    test_hamming_encoder.cpp
    test_archiver.cpp
    test_archiver_custom.cpp 
    test_parser.cpp
    test_archive_app.cpp
)


enable_testing()

add_dependencies(hamarc_tests hamarc)
target_compile_features(hamarc_tests PRIVATE cxx_std_20)

target_link_libraries(
    hamarc_tests
    PRIVATE
        GTest::gtest
        GTest::gtest_main
)

target_compile_definitions(hamarc_tests PRIVATE
    RESOURCES_DIR="${CMAKE_SOURCE_DIR}/tests/resources"
    HAMARC_EXE_PATH="$<TARGET_FILE:hamarc>"
)
include(GoogleTest)
gtest_discover_tests(hamarc_tests)
