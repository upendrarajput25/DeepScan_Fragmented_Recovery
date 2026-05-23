cmake_minimum_required(VERSION 3.14)
project(DeepScanRecover VERSION 1.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

if(MSVC)
    # Visual Studio 2019 specific flags and definitions
    add_compile_options(/W3 /EHsc)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

include(FetchContent)

# 1. Fetch ZLIB (Required by libpng)
FetchContent_Declare(
  ZLIB
  URL https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz
)
FetchContent_MakeAvailable(ZLIB)

# 2. Fetch libpng
set(PNG_SHARED OFF CACHE BOOL "Disable shared libpng" FORCE)
set(PNG_STATIC ON CACHE BOOL "Enable static libpng" FORCE)
set(PNG_TESTS OFF CACHE BOOL "Disable libpng tests" FORCE)
set(PNG_EXECUTABLES OFF CACHE BOOL "Disable libpng executables" FORCE)
FetchContent_Declare(
  libpng
  URL https://github.com/glennrp/libpng/archive/refs/tags/v1.6.43.tar.gz
)
FetchContent_MakeAvailable(libpng)

# 3. Fetch libjpeg-turbo
set(ENABLE_SHARED OFF CACHE BOOL "Disable shared libjpeg" FORCE)
set(ENABLE_STATIC ON CACHE BOOL "Enable static libjpeg" FORCE)
set(WITH_SIMD OFF CACHE BOOL "Disable SIMD to avoid NASM dependency" FORCE)
set(REQUIRE_SIMD OFF CACHE BOOL "Disable SIMD requirement" FORCE)
set(WITH_TURBOJPEG ON CACHE BOOL "Enable TurboJPEG wrapper" FORCE)
set(CMAKE_INSTALL_DOCDIR "doc" CACHE PATH "Documentation directory" FORCE)
set(CMAKE_INSTALL_DEFAULT_DOCDIR "doc" CACHE PATH "Documentation directory" FORCE)

FetchContent_Declare(
  libjpeg-turbo
  URL https://github.com/libjpeg-turbo/libjpeg-turbo/archive/refs/tags/3.0.3.tar.gz
)
FetchContent_GetProperties(libjpeg-turbo)
if(NOT libjpeg-turbo_POPULATED)
  FetchContent_Populate(libjpeg-turbo)
  # Patch the strict CMake restriction
  file(READ ${libjpeg-turbo_SOURCE_DIR}/CMakeLists.txt J_CMAKELISTS)
  string(REPLACE "message(FATAL_ERROR \"The libjpeg-turbo build system cannot be integrated into another build system using add_subdirectory().  Use ExternalProject_Add() instead.\")" "message(WARNING \"Bypassing libjpeg-turbo add_subdirectory restriction\")" J_CMAKELISTS "${J_CMAKELISTS}")
  file(WRITE ${libjpeg-turbo_SOURCE_DIR}/CMakeLists.txt "${J_CMAKELISTS}")
  add_subdirectory(${libjpeg-turbo_SOURCE_DIR} ${libjpeg-turbo_BINARY_DIR})
endif()


# Add include directories
include_directories(include src/carvers)

# If FetchContent downloaded the headers, include them
include_directories(
  ${zlib_SOURCE_DIR} 
  ${zlib_BINARY_DIR}
  ${libpng_SOURCE_DIR}
  ${libpng_BINARY_DIR}
  ${libjpeg-turbo_SOURCE_DIR}
  ${libjpeg-turbo_BINARY_DIR}
)

# Source files
set(SOURCES
    src/main.cpp
    src/BlockMap.cpp
    src/CarverManager.cpp
    src/Logger.cpp
    src/LRUCache.cpp
    src/MathUtils.cpp
    src/ThreadPool.cpp
    src/RecoveryEngine.cpp
    src/carvers/GenericCarver.cpp
    src/carvers/JpegCarver.cpp
    src/carvers/PngCarver.cpp
    src/carvers/GifCarver.cpp
    src/carvers/PdfCarver.cpp
)

add_executable(DeepScanRecover ${SOURCES})

# Link the static libraries compiled from FetchContent
target_link_libraries(DeepScanRecover PRIVATE zlibstatic png_static jpeg-static)
