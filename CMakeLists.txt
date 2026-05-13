cmake_minimum_required(VERSION 3.16)
project(vcf_importer CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra -Wpedantic)

# ----------------------------------------------------------------
# Dependencies
# ----------------------------------------------------------------
find_package(spdlog REQUIRED CONFIG)

find_package(nlohmann_json QUIET)
if(NOT nlohmann_json_FOUND)
    find_path(NLOHMANN_JSON_INCLUDE_DIR nlohmann/json.hpp
        PATHS /usr/include /usr/local/include /opt/homebrew/include)
    if(NOT NLOHMANN_JSON_INCLUDE_DIR)
        message(FATAL_ERROR "nlohmann/json.hpp not found")
    endif()
    add_library(nlohmann_json::nlohmann_json INTERFACE IMPORTED)
    target_include_directories(nlohmann_json::nlohmann_json
        INTERFACE ${NLOHMANN_JSON_INCLUDE_DIR})
endif()

find_package(GTest   REQUIRED)
find_package(Threads REQUIRED)

# libpqxx + libpq (portable across Mac/Linux)
# On macOS, libpq is keg-only via Homebrew, so we add explicit hints
find_library(PQXX_LIB pqxx REQUIRED
    HINTS /opt/homebrew/lib /opt/homebrew/opt/libpqxx/lib /usr/local/lib)
find_library(PQ_LIB pq REQUIRED
    HINTS /opt/homebrew/lib /opt/homebrew/opt/libpq/lib /usr/local/lib)
find_path(PQXX_INCLUDE pqxx/pqxx
    HINTS /opt/homebrew/include /opt/homebrew/opt/libpqxx/include /usr/local/include)

# ----------------------------------------------------------------
# Library targets (one per component)
# ----------------------------------------------------------------

# domain (header-only)
add_library(vcf_domain INTERFACE)
target_include_directories(vcf_domain INTERFACE src)

# core (header-only)
add_library(vcf_core INTERFACE)
target_include_directories(vcf_core INTERFACE src)
target_link_libraries(vcf_core INTERFACE spdlog::spdlog)

# parsing
add_library(vcf_parsing STATIC
    src/parsing/vcf_header_parser.cpp
    src/parsing/vcf_line_parser.cpp
    src/parsing/variant_json_serializer.cpp
)
target_include_directories(vcf_parsing PUBLIC src)
target_link_libraries(vcf_parsing
    PUBLIC  vcf_domain vcf_core
    PRIVATE nlohmann_json::nlohmann_json)

# dal
add_library(vcf_dal STATIC
    src/dal/postgres_variant_repository.cpp
)
target_include_directories(vcf_dal PUBLIC src ${PQXX_INCLUDE})
target_link_libraries(vcf_dal
    PUBLIC vcf_domain vcf_core vcf_parsing ${PQXX_LIB} ${PQ_LIB})

# pipeline
add_library(vcf_pipeline STATIC
    src/pipeline/import_pipeline.cpp
)
target_include_directories(vcf_pipeline PUBLIC src)
target_link_libraries(vcf_pipeline
    PUBLIC  vcf_domain vcf_core vcf_parsing vcf_dal
    PRIVATE Threads::Threads)

# app
add_library(vcf_app STATIC
    src/app/arg_parser.cpp
    src/app/env_config.cpp
)
target_include_directories(vcf_app PUBLIC src)
target_link_libraries(vcf_app
    PUBLIC vcf_core vcf_dal)

# ----------------------------------------------------------------
# Main executable
# ----------------------------------------------------------------
add_executable(vcf_importer src/app/main.cpp)
target_link_libraries(vcf_importer
    PRIVATE vcf_app vcf_pipeline vcf_dal vcf_parsing vcf_domain vcf_core
            ${PQXX_LIB} ${PQ_LIB})

# ----------------------------------------------------------------
# Tests
# ----------------------------------------------------------------
enable_testing()

add_executable(test_chromosome tests/test_chromosome.cpp)
target_include_directories(test_chromosome PRIVATE src)
target_link_libraries(test_chromosome
    PRIVATE vcf_domain vcf_core GTest::gtest_main)
add_test(NAME ChromosomeTest COMMAND test_chromosome)

add_executable(test_vcf_line_parser tests/test_vcf_line_parser.cpp)
target_include_directories(test_vcf_line_parser PRIVATE src)
target_link_libraries(test_vcf_line_parser
    PRIVATE vcf_parsing GTest::gtest_main)
add_test(NAME VcfLineParserTest COMMAND test_vcf_line_parser)

add_executable(test_json_serializer tests/test_json_serializer.cpp)
target_include_directories(test_json_serializer PRIVATE src)
target_link_libraries(test_json_serializer
    PRIVATE vcf_parsing GTest::gtest_main)
add_test(NAME JsonSerializerTest COMMAND test_json_serializer)

add_executable(test_bounded_queue tests/test_bounded_queue.cpp)
target_include_directories(test_bounded_queue PRIVATE src)
target_link_libraries(test_bounded_queue
    PRIVATE vcf_pipeline GTest::gtest_main Threads::Threads)
add_test(NAME BoundedQueueTest COMMAND test_bounded_queue)

add_executable(test_pipeline tests/test_pipeline.cpp)
target_include_directories(test_pipeline PRIVATE src)
target_link_libraries(test_pipeline
    PRIVATE vcf_pipeline vcf_parsing GTest::gtest_main Threads::Threads)
add_test(NAME PipelineTest COMMAND test_pipeline)