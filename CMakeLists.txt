cmake_minimum_required(VERSION 3.25)
project(v2g_exi LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(V2G_XSD_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../iso15118/iso15118/shared/schemas"
    CACHE PATH "Folder with V2G_CI_AppProtocol.xsd and the ISO 15118-20 schemas (not distributed here)")
option(V2G_SANITIZE "Build with address and undefined behaviour sanitizers" OFF)

if(NOT EXISTS "${V2G_XSD_DIR}")
  message(FATAL_ERROR "V2G_XSD_DIR does not exist: ${V2G_XSD_DIR}")
endif()

find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)

# --- generated headers --------------------------------------------------------
set(GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(GLOB GEN_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/generator/v2gexi_gen/*.py")
file(GLOB_RECURSE XSD_FILES CONFIGURE_DEPENDS "${V2G_XSD_DIR}/*.xsd")
set(GEN_HEADERS
  "${GEN_DIR}/v2g/sap.hpp"
  "${GEN_DIR}/v2g/iso20/common_types.hpp"
  "${GEN_DIR}/v2g/iso20/common_messages.hpp")
add_custom_command(
  OUTPUT ${GEN_HEADERS}
  COMMAND ${CMAKE_COMMAND} -E env "PYTHONPATH=${CMAKE_CURRENT_SOURCE_DIR}/generator" PYTHONDONTWRITEBYTECODE=1
          "${Python3_EXECUTABLE}" -m v2gexi_gen --xsd-dir "${V2G_XSD_DIR}" --out "${GEN_DIR}"
          --dump "${GEN_DIR}/grammars.txt"
  DEPENDS ${GEN_SOURCES} ${XSD_FILES}
  COMMENT "Generating EXI message headers"
  VERBATIM)
add_custom_target(v2g_exi_generate DEPENDS ${GEN_HEADERS})

add_library(v2g_exi INTERFACE)
add_dependencies(v2g_exi v2g_exi_generate)
target_include_directories(v2g_exi INTERFACE include "${GEN_DIR}")
target_compile_features(v2g_exi INTERFACE cxx_std_23)

# --- tests --------------------------------------------------------------------
if(PROJECT_IS_TOP_LEVEL)
  enable_testing()
  add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
  if(V2G_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all)
    add_link_options(-fsanitize=address,undefined)
  endif()

  foreach(name codec_test robustness_test random_messages)
    add_executable(${name} tests/${name}.cpp)
    target_link_libraries(${name} PRIVATE v2g_exi)
  endforeach()

  # Proves that the engine needs neither exceptions nor RTTI.
  add_library(no_exceptions OBJECT tests/no_exceptions.cpp)
  target_link_libraries(no_exceptions PRIVATE v2g_exi)
  target_compile_options(no_exceptions PRIVATE -fno-exceptions -fno-rtti)

  add_test(NAME codec COMMAND codec_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/vectors/java.tsv")
  add_test(NAME robustness COMMAND robustness_test)
endif()
