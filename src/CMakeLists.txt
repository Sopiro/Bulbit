# Download stb
FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG ae721c50eaf761660b4f90cc590453cdb0c2acd0
)

FetchContent_MakeAvailable(stb)

# Download zlib
FetchContent_Declare(
    zlib
    GIT_REPOSITORY https://github.com/madler/zlib.git
    GIT_TAG v1.3.1
    GIT_SHALLOW TRUE
)

set(ZLIB_BUILD_EXAMPLES OFF)
set(ZLIB_BUILD_TESTS OFF)
set(ZLIB_ENABLE_INSTALL OFF)

# Keep zlib's C commands out of clangd's header command inference.
block()
    set(CMAKE_EXPORT_COMPILE_COMMANDS OFF)
    FetchContent_MakeAvailable(zlib)
endblock()

# Download nanovdb
FetchContent_Populate(
    nanovdb
    GIT_REPOSITORY https://github.com/AcademySoftwareFoundation/openvdb.git
    GIT_TAG feature/nanovdb
    GIT_SHALLOW TRUE
)

file(GLOB_RECURSE SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
file(GLOB_RECURSE HEADER_FILES ${CMAKE_CURRENT_SOURCE_DIR}/../include/bulbit/*.h)

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" PREFIX "src" FILES ${SOURCE_FILES})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/../include" PREFIX "include" FILES ${HEADER_FILES})

add_library(bulbit STATIC ${HEADER_FILES} ${SOURCE_FILES})

target_precompile_headers(bulbit
    PRIVATE
    ../include/bulbit/common.h
)

target_include_directories(bulbit
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

target_include_directories(bulbit
    SYSTEM PUBLIC
    ${stb_SOURCE_DIR}
    ${nanovdb_SOURCE_DIR}/nanovdb/nanovdb
)

target_link_libraries(bulbit PUBLIC zlib)
target_compile_features(bulbit PUBLIC cxx_std_20)

set_target_properties(bulbit PROPERTIES
    CMAKE_COMPILE_WARNING_AS_ERROR ON
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)

if(MSVC)
    target_compile_options(bulbit PRIVATE /W4 /WX /wd4458 /wd4459)
else()
    target_compile_options(bulbit PRIVATE -Wall -Wextra -Wpedantic -Werror -Wno-missing-field-initializers)
endif()
