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
target_link_libraries(xml_test PRIVATE mexido_xml pugixml::pugixml)
add_test(NAME xml COMMAND xml_test "${CMAKE_CURRENT_SOURCE_DIR}/library")
add_test(NAME command_line COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/command_line.sh" $<TARGET_FILE:mexido_tool>)
if(MEXIDO_FUZZ)
  add_executable(xml_fuzz xml_fuzz.cpp)
  target_link_libraries(xml_fuzz PRIVATE mexido_xml pugixml::pugixml)
  target_include_directories(xml_fuzz PRIVATE ../src)
  target_link_options(xml_fuzz PRIVATE -fsanitize=fuzzer)
  add_executable(types_fuzz types_fuzz.cpp)
  target_link_libraries(types_fuzz PRIVATE types_messages)
  target_link_options(types_fuzz PRIVATE -fsanitize=fuzzer)
endif()

# Every other schema construct.
add_executable(general_test general_test.cpp)
target_link_libraries(general_test PRIVATE mexido_xml pugixml::pugixml)
add_test(NAME general COMMAND general_test "${CMAKE_CURRENT_SOURCE_DIR}/general")

# The options of EXI.
add_executable(deflate_test deflate_test.cpp)
target_include_directories(deflate_test PRIVATE ../src)
target_link_libraries(deflate_test PRIVATE mexido_xml)
add_test(NAME deflate COMMAND deflate_test)
if(MEXIDO_FUZZ)
  add_executable(deflate_fuzz deflate_fuzz.cpp)
  target_include_directories(deflate_fuzz PRIVATE ../src)
  target_link_libraries(deflate_fuzz PRIVATE mexido_xml)
  target_link_options(deflate_fuzz PRIVATE -fsanitize=fuzzer)
endif()

add_executable(options_test options_test.cpp)
target_link_libraries(options_test PRIVATE mexido_xml pugixml::pugixml)
target_include_directories(options_test PRIVATE ../src)  # for DEFLATE
add_test(NAME options COMMAND options_test "${CMAKE_CURRENT_SOURCE_DIR}")

# Message classes with other options than those of ISO 15118.
foreach(variant 1 2 3 4 5 6)
  set(OUT "${CMAKE_CURRENT_BINARY_DIR}/options_${variant}")
  set(HEADERS "${OUT}/include/types.hpp" "${OUT}/include/types_grammar.hpp"
              "${OUT}/include/strict.hpp" "${OUT}/include/strict_grammar.hpp")
  set(SOURCES "${OUT}/src/types_encode.cpp" "${OUT}/src/types_decode.cpp"
              "${OUT}/src/strict_encode.cpp" "${OUT}/src/strict_decode.cpp")
  add_custom_command(
    OUTPUT ${HEADERS} ${SOURCES}
    COMMAND mexido_tool generate "${CMAKE_CURRENT_SOURCE_DIR}/library/options_${variant}.conf" --out "${OUT}"
    COMMAND ${CMAKE_COMMAND} -E touch ${HEADERS} ${SOURCES}
    DEPENDS mexido_tool library/options_${variant}.conf library/types.xsd library/types_common.xsd library/strict.xsd
    VERBATIM)
  mexido_add_messages(options_${variant}_messages ${HEADERS} ${SOURCES})
  target_include_directories(options_${variant}_messages PUBLIC "${OUT}/include")
  add_executable(classes_${variant}_test classes_test.cpp)
  target_link_libraries(classes_${variant}_test PRIVATE options_${variant}_messages mexido_xml)
  add_test(NAME classes_${variant} COMMAND classes_${variant}_test "${CMAKE_CURRENT_SOURCE_DIR}/library" ${variant})
  if(variant GREATER 4)
    add_executable(compressed_${variant}_test compressed_test.cpp)
    target_include_directories(compressed_${variant}_test PRIVATE ../src)  # for DEFLATE
    target_link_libraries(compressed_${variant}_test PRIVATE options_${variant}_messages mexido_xml)
    add_test(NAME compressed_${variant} COMMAND compressed_${variant}_test "${CMAKE_CURRENT_SOURCE_DIR}/library")
  endif()
  if(MEXIDO_FUZZ)
    add_executable(types_${variant}_fuzz types_fuzz.cpp)
    target_link_libraries(types_${variant}_fuzz PRIVATE options_${variant}_messages)
    target_link_options(types_${variant}_fuzz PRIVATE -fsanitize=fuzzer)
  endif()
endforeach()

# Types with more elements than fit in the small tables. The schema is long but says little, so it is
# written here.
set(LARGE "${CMAKE_CURRENT_BINARY_DIR}/large")
set(CHOICES "")
set(ITEMS "")
set(LABELS "")
foreach(i RANGE 299)
  string(APPEND CHOICES "<xs:element name='c${i}' type='xs:int'/>\n")
  string(APPEND LABELS "<xs:attribute name='a${i}' type='xs:int'/>\n")
endforeach()
foreach(i RANGE 369)
  string(APPEND ITEMS "<xs:element name='i${i}' type='xs:int' minOccurs='0'/>\n")
endforeach()
file(CONFIGURE OUTPUT "${LARGE}/large.xsd" CONTENT "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema'
    xmlns='urn:large' targetNamespace='urn:large' elementFormDefault='qualified'>
<xs:element name='Large'><xs:complexType><xs:sequence>
  <xs:element name='choice' type='Choice' nillable='true' maxOccurs='unbounded'/>
  <xs:element name='row' type='Row' minOccurs='0'/>
  <xs:element name='labels' type='Labels' nillable='true' minOccurs='0'/>
</xs:sequence></xs:complexType></xs:element>
<xs:complexType name='Choice'><xs:choice>
@CHOICES@</xs:choice></xs:complexType>
<xs:complexType name='Row'><xs:sequence>
@ITEMS@</xs:sequence></xs:complexType>
<xs:complexType name='Labels'><xs:sequence><xs:element name='last' type='xs:int'/></xs:sequence>
@LABELS@</xs:complexType>
</xs:schema>
" @ONLY)
foreach(variant plain strict compress)
  set(OUT "${LARGE}/${variant}")
  set(OPTIONS "")
  if(variant STREQUAL strict)
    set(OPTIONS "options strict byte-aligned\n")
  elseif(variant STREQUAL compress)
    set(OPTIONS "options compress\n")
  endif()
  file(CONFIGURE OUTPUT "${OUT}.conf" CONTENT
       "${OPTIONS}namespace urn:large large large.hpp\nschema large.xsd\nmessage Large\n" @ONLY)
  set(HEADERS "${OUT}/include/large.hpp" "${OUT}/include/large_grammar.hpp")
  set(SOURCES "${OUT}/src/large_encode.cpp" "${OUT}/src/large_decode.cpp")
  add_custom_command(
    OUTPUT ${HEADERS} ${SOURCES}
    COMMAND mexido_tool generate "${OUT}.conf" --out "${OUT}"
    COMMAND ${CMAKE_COMMAND} -E touch ${HEADERS} ${SOURCES}
    DEPENDS mexido_tool "${OUT}.conf" "${LARGE}/large.xsd"
    VERBATIM)
  mexido_add_messages(large_${variant}_messages ${HEADERS} ${SOURCES})
  target_include_directories(large_${variant}_messages PUBLIC "${OUT}/include")
  add_executable(large_${variant}_test large_test.cpp)
  target_link_libraries(large_${variant}_test PRIVATE large_${variant}_messages mexido_xml)
  if(CMAKE_CXX_COMPILER_ID MATCHES Clang)  # some have this limit for fold expressions
    target_compile_options(large_${variant}_messages PUBLIC -fbracket-depth=256)
  endif()
  add_test(NAME large_${variant} COMMAND large_${variant}_test "${LARGE}/large.xsd" ${variant})
endforeach()

# What the generator does not understand must be refused, never guessed.
add_test(NAME refusals COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/refusals.sh" $<TARGET_FILE:mexido_tool>)
