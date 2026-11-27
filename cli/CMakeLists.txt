# Include tinyobj
FetchContent_Populate(
    tinyobj
    GIT_REPOSITORY "https://github.com/tinyobjloader/tinyobjloader.git"
    GIT_TAG 7dbc543d2107143ab43f32654b5ad79c7bc24899
)

# Include tinygltf
set(TINYGLTF_HEADER_ONLY ON CACHE INTERNAL "" FORCE)
set(TINYGLTF_INSTALL OFF CACHE INTERNAL "" FORCE)
FetchContent_Populate(
    tinygltf
    GIT_REPOSITORY "https://github.com/syoyo/tinygltf.git"
    GIT_TAG v2.9.6
    GIT_SHALLOW TRUE
)

# Include pugixml
FetchContent_Declare(
    pugixml
    GIT_REPOSITORY "https://github.com/zeux/pugixml.git"
    GIT_TAG v1.15
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(pugixml)

file(GLOB_RECURSE HEADER_FILES ${CMAKE_CURRENT_SOURCE_DIR}/*.h)
file(GLOB_RECURSE SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${SOURCE_FILES})

add_executable(bbcli ${HEADER_FILES} ${SOURCE_FILES})
target_precompile_headers(bbcli PRIVATE ../include/bulbit/common.h)
target_include_directories(bbcli SYSTEM PRIVATE ${tinyobj_SOURCE_DIR} ${tinygltf_SOURCE_DIR})
target_link_libraries(bbcli PRIVATE bulbit pugixml)
set_target_properties(bbcli PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)

# add_custom_command(
# TARGET bbcli POST_BUILD
# COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
# ${CMAKE_CURRENT_SOURCE_DIR}/../res/
# ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/$<CONFIG>/res/
# )
