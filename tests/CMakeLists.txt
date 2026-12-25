# The generator, on a schema of our own: the classes are generated, compiled and compared with the
# reference implementation.
set(LIBRARY "${CMAKE_CURRENT_BINARY_DIR}/library")
set(HEADERS "${LIBRARY}/include/library.hpp" "${LIBRARY}/include/library_grammar.hpp"
            "${LIBRARY}/include/people.hpp" "${LIBRARY}/include/people_grammar.hpp")
set(SOURCES "${LIBRARY}/src/library_encode.cpp" "${LIBRARY}/src/library_decode.cpp")
add_custom_command(
  OUTPUT ${HEADERS} ${SOURCES}
  COMMAND mexido_tool generate "${CMAKE_CURRENT_SOURCE_DIR}/library/mexido.conf" --out "${LIBRARY}"
  COMMAND ${CMAKE_COMMAND} -E touch ${HEADERS} ${SOURCES}  # the tool leaves unchanged files alone
  DEPENDS mexido_tool library/mexido.conf library/library.xsd library/people.xsd
  VERBATIM)
mexido_add_messages(library_messages ${HEADERS} ${SOURCES})
target_include_directories(library_messages PUBLIC "${LIBRARY}/include")

add_executable(library_test library_test.cpp)
target_link_libraries(library_test PRIVATE library_messages)
add_test(NAME library COMMAND library_test "${CMAKE_CURRENT_SOURCE_DIR}/library/exificient.tsv")

set(TYPES "${CMAKE_CURRENT_BINARY_DIR}/types")
set(HEADERS "${TYPES}/include/types.hpp" "${TYPES}/include/types_grammar.hpp")
set(SOURCES "${TYPES}/src/types_encode.cpp" "${TYPES}/src/types_decode.cpp")
add_custom_command(
  OUTPUT ${HEADERS} ${SOURCES}
  COMMAND mexido_tool generate "${CMAKE_CURRENT_SOURCE_DIR}/library/types.conf" --out "${TYPES}"
  COMMAND ${CMAKE_COMMAND} -E touch ${HEADERS} ${SOURCES}
  DEPENDS mexido_tool library/types.conf library/types.xsd library/types_common.xsd
  VERBATIM)
mexido_add_messages(types_messages ${HEADERS} ${SOURCES})
target_include_directories(types_messages PUBLIC "${TYPES}/include")

add_executable(types_test types_test.cpp)
target_link_libraries(types_test PRIVATE types_messages)
add_test(NAME types COMMAND types_test "${CMAKE_CURRENT_SOURCE_DIR}/library/types.tsv")

# The same documents as XML, with the schema loaded at run time.
add_executable(xml_test xml_test.cpp)
target_link_libraries(xml_test PRIVATE mexido_xml)
add_test(NAME xml COMMAND xml_test "${CMAKE_CURRENT_SOURCE_DIR}/library")
add_test(NAME command_line COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/command_line.sh" $<TARGET_FILE:mexido_tool>)
if(MEXIDO_FUZZ)
  add_executable(xml_fuzz xml_fuzz.cpp)
  target_link_libraries(xml_fuzz PRIVATE mexido_xml)
  target_link_options(xml_fuzz PRIVATE -fsanitize=fuzzer)
  add_executable(types_fuzz types_fuzz.cpp)
  target_link_libraries(types_fuzz PRIVATE types_messages)
  target_link_options(types_fuzz PRIVATE -fsanitize=fuzzer)
endif()

# Every other schema construct.
add_executable(general_test general_test.cpp)
target_link_libraries(general_test PRIVATE mexido_xml)
add_test(NAME general COMMAND general_test "${CMAKE_CURRENT_SOURCE_DIR}/general")

# What the generator does not understand must be refused, never guessed.
add_test(NAME refusals COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/refusals.sh" $<TARGET_FILE:mexido_tool>)
