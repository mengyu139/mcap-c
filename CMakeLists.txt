# Proto MCAP static library configuration

file(GLOB PROTO_MCAP_CORE_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)

file(GLOB_RECURSE PROTO_MCAP_PROTO_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/proto_gen/*.c"
)

add_library(proto_mcap STATIC
    ${PROTO_MCAP_CORE_SOURCES}
    ${PROTO_MCAP_PROTO_SOURCES}
)

add_library(proto-mcap::proto_mcap ALIAS proto_mcap)

set_target_properties(proto_mcap PROPERTIES
    OUTPUT_NAME "proto-mcap"
)

target_include_directories(proto_mcap
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/proto_gen
)

if(MSVC)
    target_compile_options(proto_mcap PRIVATE /W4)
else()
    target_compile_options(proto_mcap PRIVATE -Wall -Wextra)
endif()

if(NOT WIN32)
    target_link_libraries(proto_mcap PUBLIC m)
endif()

target_link_libraries(proto_mcap PUBLIC "protobuf-c")
