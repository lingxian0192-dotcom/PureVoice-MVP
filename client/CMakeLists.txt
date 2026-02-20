cmake_minimum_required(VERSION 3.14)

project(PureVoiceClient LANGUAGES CXX C)

# ==============================================================================
# 1. Project Configuration
# ==============================================================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Static Linking for MSVC Runtime (/MT) to create a standalone EXE
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
    add_compile_options($<$<CONFIG:Release>:/O2>) # Max Optimization
    add_compile_options($<$<CONFIG:Release>:/Ob2>) # Inline Expansion
    add_link_options($<$<CONFIG:Release>:/LTCG>)   # Link Time Code Generation
endif()

# Output Directory
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ==============================================================================
# 2. Dependencies (FetchContent for missing libs)
# ==============================================================================
include(FetchContent)

# 2.1 ImGui (Immediate Mode GUI)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        docking # Use docking branch for multi-viewport support if needed
)
FetchContent_MakeAvailable(imgui)

# Create a library for ImGui
add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
)
target_include_directories(imgui PUBLIC 
    ${imgui_SOURCE_DIR} 
    ${imgui_SOURCE_DIR}/backends
)

# 2.2 Opus (Audio Codec)
set(OPUS_BUILD_SHARED_LIBRARY OFF CACHE BOOL "Build static library" FORCE)
set(OPUS_BUILD_TESTING OFF CACHE BOOL "Build tests" FORCE)
set(OPUS_BUILD_PROGRAMS OFF CACHE BOOL "Build programs" FORCE)

FetchContent_Declare(
    opus
    GIT_REPOSITORY https://github.com/xiph/opus.git
    GIT_TAG        v1.4
)
FetchContent_MakeAvailable(opus)

# ==============================================================================
# 3. Source Files
# ==============================================================================
file(GLOB_RECURSE CLIENT_SOURCES
    "src/*.cpp"
    "src/*.h"
)

# ==============================================================================
# 4. Executable Target
# ==============================================================================
add_executable(PureVoiceClient ${CLIENT_SOURCES})

# Include Directories
target_include_directories(PureVoiceClient PRIVATE
    src
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
    ${opus_SOURCE_DIR}/include
)

# Link Libraries
target_link_libraries(PureVoiceClient PRIVATE
    imgui
    opus
    d3d11
    d3dcompiler
    dwmapi
    ws2_32
    winmm  # For timeBeginPeriod/multimedia timers if needed
)

# Windows Subsystem (GUI application, no console window in Release)
if(MSVC)
    set_target_properties(PureVoiceClient PROPERTIES WIN32_EXECUTABLE ON)
endif()

# Post-Build: Copy to install folder or similar (Optional)
message(STATUS "Build configuration ready for PureVoice Client MVP")
