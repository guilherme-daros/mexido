cmake_minimum_required(VERSION 3.25)
project(mexido LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(MEXIDO_XSD_DIR "" CACHE PATH
    "Folder with V2G_CI_AppProtocol.xsd and the ISO 15118-20 schemas (not distributed here)")
option(MEXIDO_SANITIZE "Build with address and undefined behaviour sanitizers" OFF)

if(NOT EXISTS "${MEXIDO_XSD_DIR}/V2G_CI_AppProtocol.xsd")
  message(FATAL_ERROR "Set MEXIDO_XSD_DIR to the folder that holds V2G_CI_AppProtocol.xsd, for example\n"
                      "  -DMEXIDO_XSD_DIR=<iso15118 checkout>/iso15118/shared/schemas")
endif()

find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)

# --- generated code -----------------------------------------------------------
set(GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(GLOB GEN_SCRIPTS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/generator/mexido_gen/*.py")
file(GLOB_RECURSE XSD_FILES CONFIGURE_DEPENDS "${MEXIDO_XSD_DIR}/*.xsd")
set(GEN_HEADERS)
foreach(name sap xmldsig iso20/common_types iso20/common_messages iso20/dc iso20/ac)
  list(APPEND GEN_HEADERS "${GEN_DIR}/v2g/${name}.hpp" "${GEN_DIR}/v2g/${name}_grammar.hpp")
endforeach()
set(GEN_SOURCES)
foreach(name sap iso20/common_messages iso20/dc iso20/ac)
  list(APPEND GEN_SOURCES "${GEN_DIR}/v2g/${name}_encode.cpp" "${GEN_DIR}/v2g/${name}_decode.cpp")
endforeach()
add_custom_command(
  OUTPUT ${GEN_HEADERS} ${GEN_SOURCES}
  COMMAND ${CMAKE_COMMAND} -E env "PYTHONPATH=${CMAKE_CURRENT_SOURCE_DIR}/generator" PYTHONDONTWRITEBYTECODE=1
          "${Python3_EXECUTABLE}" -m mexido_gen --xsd-dir "${MEXIDO_XSD_DIR}" --out "${GEN_DIR}"
          --dump "${GEN_DIR}/grammars.txt"
  DEPENDS ${GEN_SCRIPTS} ${XSD_FILES}
  COMMENT "Generating EXI message code"
  VERBATIM)

if(PROJECT_IS_TOP_LEVEL)
  add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
  if(MEXIDO_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all)
    add_link_options(-fsanitize=address,undefined)
  endif()
endif()

add_library(mexido STATIC ${GEN_SOURCES} ${GEN_HEADERS})
target_include_directories(mexido PUBLIC include "${GEN_DIR}")
target_compile_features(mexido PUBLIC cxx_std_23)
# The codec needs neither, and building it this way keeps it so. UBSan's vptr check needs RTTI.
target_compile_options(mexido PRIVATE -fno-exceptions $<$<NOT:$<BOOL:${MEXIDO_SANITIZE}>>:-fno-rtti>)

# --- tests --------------------------------------------------------------------
if(PROJECT_IS_TOP_LEVEL)
  enable_testing()
  foreach(name codec_test robustness_test random_messages)
    add_executable(${name} tests/${name}.cpp)
    target_link_libraries(${name} PRIVATE mexido)
  endforeach()

  add_test(NAME codec COMMAND codec_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/vectors/java.tsv")
  foreach(seed RANGE 1 12)  # small parts, so that ctest -j can spread them
    add_test(NAME robustness_${seed} COMMAND robustness_test ${seed})
  endforeach()
endif()

# --- example charger ----------------------------------------------------------
if(PROJECT_IS_TOP_LEVEL AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  add_library(secc_session STATIC examples/secc/session.cpp)
  target_include_directories(secc_session PUBLIC examples/secc)
  target_link_libraries(secc_session PUBLIC mexido)

  add_executable(secc_test examples/secc/session_test.cpp)
  target_include_directories(secc_test PRIVATE tests)
  target_link_libraries(secc_test PRIVATE secc_session)
  add_test(NAME secc COMMAND secc_test)

  add_executable(secc examples/secc/main.cpp)
  target_link_libraries(secc PRIVATE secc_session)
  if(NOT MEXIDO_SANITIZE)
    target_link_options(secc PRIVATE -static)  # so that it also runs in JosEV's container
  endif()
endif()
