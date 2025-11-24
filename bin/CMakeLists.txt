add_executable(
    hamarc
    main.cpp
    archive.cpp
    util.cpp
    HammingEncoder.cpp
    BitStream.cpp
    parser.cpp
    ArchiveApp.cpp
)

target_compile_features(hamarc PRIVATE cxx_std_20)
