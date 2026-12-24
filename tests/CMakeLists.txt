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

# What the generator does not understand must be refused, never guessed.
add_test(NAME refusals COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/refusals.sh" $<TARGET_FILE:mexido_tool>)
