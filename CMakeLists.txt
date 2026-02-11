cmake_minimum_required(VERSION 3.20)
project(CausalHypergraph VERSION 1.0.0 LANGUAGES CXX)

# C++20 Standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler flags
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror=return-type)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_compile_options(-g -O0)
    elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O3 -DNDEBUG)
        if(NOT CMAKE_CROSSCOMPILING)
            add_compile_options(-march=native)
        endif()
    endif()
elseif(MSVC)
    add_compile_options(/W4 /WX)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_compile_options(/Od /Zi)
    elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(/O2 /DNDEBUG)
    endif()
endif()

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Find packages
find_package(Threads REQUIRED)

# External libraries (header-only or submodules)
# Crow - Web framework
if(EXISTS "${CMAKE_SOURCE_DIR}/external/crow/include")
    add_library(crow INTERFACE)
    target_include_directories(crow INTERFACE ${CMAKE_SOURCE_DIR}/external/crow/include)
    message(STATUS "Found Crow at external/crow")
else()
    message(WARNING "Crow not found at external/crow - will need to be added")
endif()

# nlohmann/json
if(EXISTS "${CMAKE_SOURCE_DIR}/external/nlohmann_json/include")
    add_library(nlohmann_json INTERFACE)
    target_include_directories(nlohmann_json INTERFACE ${CMAKE_SOURCE_DIR}/external/nlohmann_json/include)
    add_library(nlohmann_json::nlohmann_json ALIAS nlohmann_json)
    message(STATUS "Found nlohmann/json at external/nlohmann_json")
else()
    message(WARNING "nlohmann/json not found - will need to be added")
endif()

# spdlog
if(EXISTS "${CMAKE_SOURCE_DIR}/external/spdlog/include")
    add_library(spdlog INTERFACE)
    target_include_directories(spdlog INTERFACE ${CMAKE_SOURCE_DIR}/external/spdlog/include)
    message(STATUS "Found spdlog at external/spdlog")
else()
    message(WARNING "spdlog not found - will need to be added")
endif()

# Build backend
add_subdirectory(backend)

# Print summary
message(STATUS "")
message(STATUS "===== Causal Hypergraph Configuration =====")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "C++ standard: C++${CMAKE_CXX_STANDARD}")
message(STATUS "Install prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "==========================================")
message(STATUS "")
