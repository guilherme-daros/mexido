cmake_minimum_required(VERSION 3.25)
project(mexido LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(MEXIDO_XSD_DIR "" CACHE PATH
    "Folder with the ISO 15118-20 schemas. Only needed to regenerate the message classes")
option(MEXIDO_TESTS "Build the tests and the example charger" ${PROJECT_IS_TOP_LEVEL})
option(MEXIDO_PYTHON "Build the Python binding" ${PROJECT_IS_TOP_LEVEL})
option(MEXIDO_SANITIZE "Build with address and undefined behaviour sanitizers" OFF)

option(MEXIDO_FUZZ "Build the fuzzer, with sanitizers (needs Clang)" OFF)
if(MEXIDO_FUZZ)
  set(MEXIDO_SANITIZE ON)
endif()

if(PROJECT_IS_TOP_LEVEL)
  add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
  if(MEXIDO_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all)
    add_link_options(-fsanitize=address,undefined)
  endif()
  if(MEXIDO_FUZZ)
    add_compile_options(-fsanitize=fuzzer-no-link)
  endif()
endif()

set(MESSAGE_SOURCES)
foreach(name sap xmldsig iso20/common_messages iso20/dc iso20/ac)
  list(APPEND MESSAGE_SOURCES "src/v2g/${name}_encode.cpp" "src/v2g/${name}_decode.cpp")
endforeach()
add_library(mexido STATIC ${MESSAGE_SOURCES})
target_include_directories(mexido PUBLIC include)
target_compile_features(mexido PUBLIC cxx_std_23)
set_target_properties(mexido PROPERTIES POSITION_INDEPENDENT_CODE ON)
# The codec needs neither, and building it this way keeps it so. UBSan's vptr check needs RTTI.
target_compile_options(mexido PRIVATE -fno-exceptions $<$<NOT:$<BOOL:${MEXIDO_SANITIZE}>>:-fno-rtti>)

# --- message classes ----------------------------------------------------------
# They are part of the repository. After a change to the generator or the schemas, configure with
# MEXIDO_XSD_DIR and build the target "regenerate"; a test tells when that was forgotten.
if(MEXIDO_PYTHON OR MEXIDO_XSD_DIR)
  find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
endif()
if(MEXIDO_XSD_DIR)
  set(GENERATE ${CMAKE_COMMAND} -E env "PYTHONPATH=${CMAKE_CURRENT_SOURCE_DIR}/generator" PYTHONDONTWRITEBYTECODE=1
      "${Python3_EXECUTABLE}" -m mexido_gen --xsd-dir "${MEXIDO_XSD_DIR}" --out "${CMAKE_CURRENT_SOURCE_DIR}")
  add_custom_target(regenerate COMMAND ${GENERATE} VERBATIM)
endif()

# --- tests --------------------------------------------------------------------
if(MEXIDO_TESTS)
  enable_testing()
  foreach(name codec_test robustness_test random_messages)
    add_executable(${name} tests/${name}.cpp)
    target_link_libraries(${name} PRIVATE mexido)
  endforeach()

  add_test(NAME codec COMMAND codec_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/vectors/java.tsv"
                                         "${CMAKE_CURRENT_SOURCE_DIR}/tests/vectors/cbexigen.tsv"
                                         "${CMAKE_CURRENT_SOURCE_DIR}/tests/vectors/session.tsv")
  if(MEXIDO_XSD_DIR)
    add_test(NAME message_classes_up_to_date COMMAND ${GENERATE} --check)
  endif()
  foreach(seed RANGE 1 12)  # small parts, so that ctest -j can spread them
    add_test(NAME robustness_${seed} COMMAND robustness_test ${seed})
  endforeach()
endif()

if(MEXIDO_TESTS AND NOT MEXIDO_SANITIZE)
  add_executable(benchmark bench/benchmark.cpp)
  target_link_libraries(benchmark PRIVATE mexido)
endif()

if(MEXIDO_FUZZ)
  add_executable(fuzz tests/fuzz.cpp)
  target_link_libraries(fuzz PRIVATE mexido)
  target_link_options(fuzz PRIVATE -fsanitize=fuzzer)
endif()

# --- Python binding -----------------------------------------------------------
if(MEXIDO_PYTHON)
  add_library(mexido_python SHARED python/library.cpp)
  target_link_libraries(mexido_python PRIVATE mexido)
  set(PACKAGE_DIR "${CMAKE_CURRENT_BINARY_DIR}/python/mexido")
  set_target_properties(mexido_python PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${PACKAGE_DIR}" CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
  add_custom_command(TARGET mexido_python POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/python/mexido/__init__.py" "${PACKAGE_DIR}/__init__.py")
  if(MEXIDO_TESTS AND NOT MEXIDO_SANITIZE)  # Python itself would have to be sanitized
    add_test(NAME python COMMAND ${CMAKE_COMMAND} -E env "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python"
             "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/python_test.py"
             "${CMAKE_CURRENT_SOURCE_DIR}/tests/vectors")
  endif()
endif()

# --- example charger ----------------------------------------------------------
if(MEXIDO_TESTS AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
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
