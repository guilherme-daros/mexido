set(MEXIDO_XSD_DIR "" CACHE PATH
    "Folder with the ISO 15118-20 schemas. Only needed to regenerate the V2G message classes")
option(MEXIDO_PYTHON "Build the Python binding of the V2G messages" ON)

set(SOURCES)
foreach(name sap xmldsig iso20/common_messages iso20/dc iso20/ac)
  list(APPEND SOURCES "src/v2g/${name}_encode.cpp" "src/v2g/${name}_decode.cpp")
endforeach()
mexido_add_messages(mexido_v2g ${SOURCES})
target_include_directories(mexido_v2g PUBLIC include)
set(CHECKS "${PROJECT_SOURCE_DIR}/tests")  # for check.hpp

# --- message classes ----------------------------------------------------------
# They are part of the repository. After a change to the generator or the schemas, configure with
# MEXIDO_XSD_DIR and build the target "regenerate"; a test tells when that was forgotten.
if(MEXIDO_XSD_DIR AND MEXIDO_TOOL)
  set(GENERATE mexido_tool generate "${CMAKE_CURRENT_SOURCE_DIR}/mexido.conf"
      --xsd-dir "${MEXIDO_XSD_DIR}" --xsd-dir "${MEXIDO_XSD_DIR}/iso15118_20")
  add_custom_target(regenerate COMMAND ${GENERATE} VERBATIM)
endif()

# --- tests --------------------------------------------------------------------
if(MEXIDO_TESTS)
  foreach(name codec_test robustness_test random_messages)
    add_executable(${name} tests/${name}.cpp)
    target_link_libraries(${name} PRIVATE mexido_v2g)
    target_include_directories(${name} PRIVATE "${CHECKS}")
  endforeach()

  set(VECTORS "${CMAKE_CURRENT_SOURCE_DIR}/tests/vectors")
  add_test(NAME codec COMMAND codec_test "${VECTORS}/java.tsv" "${VECTORS}/cbexigen.tsv" "${VECTORS}/session.tsv")
  if(TARGET regenerate)
    add_test(NAME message_classes_up_to_date COMMAND ${GENERATE} --check)

    add_executable(xml_messages tests/xml_messages.cpp)
    target_link_libraries(xml_messages PRIVATE mexido_xml)
    target_include_directories(xml_messages PRIVATE "${CHECKS}")
    add_test(NAME xml_messages COMMAND xml_messages "${MEXIDO_XSD_DIR}"
             "${VECTORS}/java.tsv" "${VECTORS}/cbexigen.tsv" "${VECTORS}/session.tsv")
  endif()
  foreach(seed RANGE 1 12)  # small parts, so that ctest -j can spread them
    add_test(NAME robustness_${seed} COMMAND robustness_test ${seed})
  endforeach()
endif()

if(MEXIDO_TESTS AND NOT MEXIDO_SANITIZE)
  add_executable(benchmark bench/benchmark.cpp)
  target_link_libraries(benchmark PRIVATE mexido_v2g)
  target_include_directories(benchmark PRIVATE "${CHECKS}")
endif()

if(MEXIDO_FUZZ)
  add_executable(fuzz tests/fuzz.cpp)
  target_link_libraries(fuzz PRIVATE mexido_v2g)
  target_link_options(fuzz PRIVATE -fsanitize=fuzzer)
endif()

# --- Python binding -----------------------------------------------------------
if(MEXIDO_PYTHON)
  find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
  add_library(mexido_v2g_python SHARED python/library.cpp)
  target_link_libraries(mexido_v2g_python PRIVATE mexido_v2g)
  set(PACKAGE_DIR "${CMAKE_CURRENT_BINARY_DIR}/python/mexido_v2g")
  set_target_properties(mexido_v2g_python PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${PACKAGE_DIR}" CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
  add_custom_command(TARGET mexido_v2g_python POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/python/mexido_v2g/__init__.py" "${PACKAGE_DIR}/__init__.py")
  if(MEXIDO_TESTS AND NOT MEXIDO_SANITIZE)  # Python itself would have to be sanitized
    add_test(NAME python COMMAND ${CMAKE_COMMAND} -E env "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python"
             "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/python_test.py" "${VECTORS}")
  endif()
endif()

# --- simulated charger --------------------------------------------------------
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  add_library(secc_session STATIC secc/session.cpp)
  target_include_directories(secc_session PUBLIC secc)
  target_link_libraries(secc_session PUBLIC mexido_v2g)

  add_executable(secc secc/main.cpp)
  target_link_libraries(secc PRIVATE secc_session)
  if(NOT MEXIDO_SANITIZE)
    target_link_options(secc PRIVATE -static)  # so that it also runs in JosEV's container
  endif()

  if(MEXIDO_TESTS)
    add_executable(secc_test secc/session_test.cpp)
    target_include_directories(secc_test PRIVATE tests "${CHECKS}")
    target_link_libraries(secc_test PRIVATE secc_session)
    add_test(NAME secc COMMAND secc_test)
  endif()
endif()
