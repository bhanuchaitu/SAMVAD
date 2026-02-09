# ============================================================================
# SAMVAD — Root CMakeLists.txt
# World's most accurate chord & raga detection system
# ============================================================================
cmake_minimum_required(VERSION 3.20)

project(SAMVAD
    VERSION 0.1.0
    DESCRIPTION "Intelligent Chord & Raga Detection System"
    LANGUAGES CXX C
)

# ============================================================================
# Global Settings
# ============================================================================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build type default
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
        "Debug" "Release" "RelWithDebInfo" "MinSizeRel")
endif()

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# ============================================================================
# Compiler Hardening Flags (Security: S6)
# ============================================================================
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -Wall -Wextra -Wpedantic -Werror=return-type
        -fstack-protector-strong
        -D_FORTIFY_SOURCE=2
    )
    if(NOT APPLE)
        add_link_options(-pie)
    endif()
    # Sanitizers in Debug mode
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        option(SAMVAD_ENABLE_ASAN "Enable AddressSanitizer" ON)
        option(SAMVAD_ENABLE_TSAN "Enable ThreadSanitizer" OFF)
        option(SAMVAD_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" ON)
        if(SAMVAD_ENABLE_ASAN)
            add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
            add_link_options(-fsanitize=address)
        endif()
        if(SAMVAD_ENABLE_TSAN)
            add_compile_options(-fsanitize=thread)
            add_link_options(-fsanitize=thread)
        endif()
        if(SAMVAD_ENABLE_UBSAN)
            add_compile_options(-fsanitize=undefined)
            add_link_options(-fsanitize=undefined)
        endif()
    endif()
elseif(MSVC)
    add_compile_options(/W4 /WX /GS /DYNAMICBASE /NXCOMPAT /guard:cf)
    add_link_options(/DYNAMICBASE /NXCOMPAT /guard:cf)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_compile_options(/RTC1)
    endif()
endif()

# ============================================================================
# Dependencies
# ============================================================================

# --- JUCE 8.x ---
option(SAMVAD_USE_SYSTEM_JUCE "Use system-installed JUCE" OFF)
if(NOT SAMVAD_USE_SYSTEM_JUCE)
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.3
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# --- pybind11 2.11+ ---
option(SAMVAD_ENABLE_PYTHON "Enable embedded Python via pybind11" ON)
if(SAMVAD_ENABLE_PYTHON)
    FetchContent_Declare(
        pybind11
        GIT_REPOSITORY https://github.com/pybind/pybind11.git
        GIT_TAG        v2.13.6
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(pybind11)
endif()

# --- Catch2 3.x (Testing) ---
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.7.1
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(Catch2)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)

# ============================================================================
# Core Library — samvad_core
# ============================================================================
add_library(samvad_core STATIC
    # Core
    src/core/Engine.cpp
    src/core/TemporalBuffer.cpp
    src/core/ThreadPool.cpp
    src/core/ObjectPool.cpp
    src/core/LockFreeQueue.cpp
    src/core/MidiInputHandler.cpp
    src/core/AudioInputHandler.cpp
    src/core/StateManager.cpp
    src/core/MemoryMappedFile.cpp
    src/core/StreamingAnalyzer.cpp
    src/core/LatencyProfiler.cpp
    src/core/UIMessageQueue.cpp
    src/core/UIRenderer.cpp
    src/core/BatchProcessor.cpp
    # Western Brain
    src/western/ChordDetector.cpp
    src/western/PitchClassSet.cpp
    src/western/ChordTemplates.cpp
    src/western/RootDetector.cpp
    src/western/FunctionalHarmony.cpp
    # Indian Brain
    src/indian/RagaDetector.cpp
    src/indian/SwaraMapper.cpp
    src/indian/NGramAnalyzer.cpp
    src/indian/GamakaDetector.cpp
    src/indian/RagaDatabase.cpp
    # Common
    src/common/MusicTypes.cpp
)

target_include_directories(samvad_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(samvad_core PUBLIC
    juce::juce_core
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_utils
    juce::juce_data_structures
)

if(SAMVAD_ENABLE_PYTHON)
    target_link_libraries(samvad_core PUBLIC pybind11::embed)
    target_compile_definitions(samvad_core PUBLIC SAMVAD_PYTHON_ENABLED=1)
endif()

target_compile_definitions(samvad_core PUBLIC
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

# ============================================================================
# Console Application — samvad_cli (Phase 1 test app)
# ============================================================================
add_executable(samvad_cli
    src/app/main.cpp
)

target_link_libraries(samvad_cli PRIVATE samvad_core)

# ============================================================================
# Tests
# ============================================================================
enable_testing()
include(CTest)
include(Catch)

add_executable(samvad_tests
    tests/test_main.cpp
    tests/core/test_temporal_buffer.cpp
    tests/core/test_lock_free_queue.cpp
    tests/core/test_object_pool.cpp
    tests/core/test_anti_flicker.cpp
    tests/core/test_accuracy.cpp
    tests/core/test_latency_benchmark.cpp
    tests/western/test_pitch_class_set.cpp
    tests/western/test_chord_detector.cpp
    tests/western/test_chord_templates.cpp
    tests/western/test_root_detector.cpp
    tests/indian/test_swara_mapper.cpp
    tests/indian/test_ngram_analyzer.cpp
)

target_link_libraries(samvad_tests PRIVATE
    samvad_core
    Catch2::Catch2WithMain
)

catch_discover_tests(samvad_tests)

# ============================================================================
# Install
# ============================================================================
install(TARGETS samvad_cli RUNTIME DESTINATION bin)

# ============================================================================
# Summary
# ============================================================================
message(STATUS "")
message(STATUS "====================================")
message(STATUS "  SAMVAD v${PROJECT_VERSION}")
message(STATUS "====================================")
message(STATUS "  Build type:    ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ Standard:  ${CMAKE_CXX_STANDARD}")
message(STATUS "  Python:        ${SAMVAD_ENABLE_PYTHON}")
message(STATUS "  Compiler:      ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "====================================")
message(STATUS "")
