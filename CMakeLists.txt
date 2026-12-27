cmake_minimum_required(VERSION 3.25)
project(mexido LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MEXIDO_TOOL "Build the command line tool and the XML library" ${PROJECT_IS_TOP_LEVEL})
option(MEXIDO_EXAMPLES "Build the examples" ${PROJECT_IS_TOP_LEVEL})
option(MEXIDO_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
option(MEXIDO_SANITIZE "Build with address and undefined behaviour sanitizers" OFF)
option(MEXIDO_FUZZ "Build the fuzzer, with sanitizers (needs Clang)" OFF)
if(MEXIDO_FUZZ)
  set(MEXIDO_SANITIZE ON)
endif()

# Before our own compiler options, which are not meant for other people's code.
if(MEXIDO_TOOL)
  include(FetchContent)
  FetchContent_Declare(pugixml
    URL https://github.com/zeux/pugixml/releases/download/v1.16/pugixml-1.16.tar.gz
    URL_HASH SHA256=4cee1ca4aad395170f4c7a07824f3bdd41f28316c6e1e1090a1425b278ec0b4b
    SYSTEM EXCLUDE_FROM_ALL FIND_PACKAGE_ARGS)
  FetchContent_MakeAvailable(pugixml)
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
  if(MEXIDO_TESTS)
    enable_testing()
  endif()
endif()

# --- the engine, which is all that a device needs besides its message classes --------------------
add_library(mexido INTERFACE)
target_include_directories(mexido INTERFACE include)
target_compile_features(mexido INTERFACE cxx_std_23)

# Compiles message classes. The engine needs neither exceptions nor RTTI, and building it this way
# keeps it so. UBSan's vptr check needs RTTI.
function(mexido_add_messages name)
  add_library(${name} STATIC ${ARGN})
  target_link_libraries(${name} PUBLIC mexido)
  set_target_properties(${name} PROPERTIES POSITION_INDEPENDENT_CODE ON)
  target_compile_options(${name} PRIVATE -fno-exceptions $<$<NOT:$<BOOL:${MEXIDO_SANITIZE}>>:-fno-rtti>)
endfunction()

# --- XML with a schema loaded at run time, and the tool: both for computers ---------------------
if(MEXIDO_TOOL)
  add_library(mexido_xml STATIC
              src/schema/automaton.cpp src/schema/grammar.cpp src/schema/pattern.cpp src/schema/xsd.cpp
              src/values/representations.cpp src/values/values.cpp
              src/compression/deflate.cpp
              src/codec/codec_state.cpp src/codec/decoder.cpp src/codec/encoder.cpp src/codec/entities.cpp src/codec/xml.cpp)
  target_include_directories(mexido_xml PRIVATE src)
  target_link_libraries(mexido_xml PUBLIC mexido PRIVATE pugixml::pugixml)

  add_executable(mexido_tool tool/main.cpp tool/config.cpp tool/emit.cpp)
  set_target_properties(mexido_tool PROPERTIES OUTPUT_NAME mexido)
  target_include_directories(mexido_tool PRIVATE src)
  target_link_libraries(mexido_tool PRIVATE mexido_xml pugixml::pugixml)
endif()

if(MEXIDO_TESTS AND MEXIDO_TOOL)
  add_subdirectory(tests)
endif()
if(MEXIDO_EXAMPLES)
  add_subdirectory(examples/v2g)

  # Firmware on emulated microcontrollers, if the machine has what that takes. The script can also
  # run QEMU from Docker.
  find_program(MEXIDO_ARM_COMPILER arm-none-eabi-g++)
  find_program(MEXIDO_QEMU qemu-system-arm)
  if(MEXIDO_TESTS AND MEXIDO_TOOL AND MEXIDO_ARM_COMPILER AND MEXIDO_QEMU)
    add_test(NAME bare_metal COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/examples/bare_metal/run.sh"
             $<TARGET_FILE:mexido_tool> "${CMAKE_CURRENT_BINARY_DIR}/bare_metal")
  endif()
endif()
