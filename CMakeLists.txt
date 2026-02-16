cmake_minimum_required(VERSION 3.20)
project(ProImageEditor VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Options
option(BUILD_TESTS "Build test suite" ON)
option(ENABLE_PROFILING "Enable performance profiling" OFF)

# Find packages
find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)

# --------------------------------------------------
# GLAD Library (Local Source)
# --------------------------------------------------
add_library(glad STATIC src/glad_gl.c)
target_include_directories(glad PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
if(UNIX AND NOT APPLE)
    target_link_libraries(glad PUBLIC dl)
endif()

# --------------------------------------------------
# ImGui Library
# --------------------------------------------------
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/imgui/CMakeLists.txt")
    add_subdirectory(external/imgui)
endif()

# --------------------------------------------------
# Main Sources & Library
# --------------------------------------------------
file(GLOB_RECURSE SOURCES 
    "src/core/*.cpp"
    "src/graphics/*.cpp"
    "src/image/*.cpp"
    "src/layers/*.cpp"
    "src/nodes/*.cpp"
    "src/filters/*.cpp"
    "src/tools/*.cpp"
    "src/ui/*.cpp"
    "src/plugin/*.cpp"
    "src/utils/*.cpp"
)

file(GLOB_RECURSE HEADERS "include/*.hpp")

# Create library
add_library(ProImageEditorLib STATIC ${SOURCES} ${HEADERS})

target_include_directories(ProImageEditorLib PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/external/glm
    ${CMAKE_CURRENT_SOURCE_DIR}/external/stb
    ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui
    ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui/backends
)

target_link_libraries(ProImageEditorLib PUBLIC
    OpenGL::GL
    glfw
    glad
)

if(TARGET imgui)
    target_link_libraries(ProImageEditorLib PUBLIC imgui)
endif()

if(UNIX AND NOT APPLE)
    target_link_libraries(ProImageEditorLib PUBLIC pthread dl)
endif()

# Suppress warnings
target_compile_options(ProImageEditorLib PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-Wno-unused-parameter -Wno-unused-variable -Wno-missing-field-initializers>
    $<$<CXX_COMPILER_ID:Clang>:-Wno-unused-parameter -Wno-unused-variable -Wno-missing-field-initializers>
)

# --------------------------------------------------
# Main Executable
# --------------------------------------------------
add_executable(ProImageEditor main.cpp)
target_link_libraries(ProImageEditor PRIVATE ProImageEditorLib)

# Copy shaders and resources
add_custom_command(TARGET ProImageEditor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:ProImageEditor>/shaders
)

add_custom_command(TARGET ProImageEditor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/resources $<TARGET_FILE_DIR:ProImageEditor>/resources
)

if(ENABLE_PROFILING)
    target_compile_definitions(ProImageEditorLib PUBLIC PROFILING_ENABLED)
endif()
