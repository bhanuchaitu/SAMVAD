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

# --- ONNX Runtime (Phase 4 — Polyphonic Transcription) ---
# Set ONNX_RUNTIME_DIR to the path of a pre-built ONNX Runtime SDK, e.g.:
#   cmake -DONNX_RUNTIME_DIR="C:/onnxruntime" ...
option(SAMVAD_ENABLE_ONNX "Enable ONNX Runtime for ML-based transcription" OFF)
if(SAMVAD_ENABLE_ONNX AND DEFINED ONNX_RUNTIME_DIR)
    find_library(ONNXRUNTIME_LIB
        NAMES onnxruntime
        HINTS "${ONNX_RUNTIME_DIR}/lib"
        REQUIRED
    )
    if(ONNXRUNTIME_LIB)
        message(STATUS "ONNX Runtime found: ${ONNXRUNTIME_LIB}")
        add_library(onnxruntime SHARED IMPORTED)
        set_target_properties(onnxruntime PROPERTIES
            IMPORTED_IMPLIB "${ONNXRUNTIME_LIB}"
            INTERFACE_INCLUDE_DIRECTORIES "${ONNX_RUNTIME_DIR}/include"
        )
        if(WIN32)
            set_target_properties(onnxruntime PROPERTIES
                IMPORTED_LOCATION "${ONNX_RUNTIME_DIR}/lib/onnxruntime.dll")
        endif()
    else()
        message(WARNING "SAMVAD_ENABLE_ONNX=ON but onnxruntime not found at ${ONNX_RUNTIME_DIR}")
        set(SAMVAD_ENABLE_ONNX OFF)
    endif()
endif()

# --- nlohmann/json (Phase 2 — JSON raga loading) ---
option(SAMVAD_ENABLE_JSON "Enable nlohmann/json for raga JSON loading" ON)
if(SAMVAD_ENABLE_JSON)
    FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG        v3.11.3
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(nlohmann_json)
endif()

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
    # Core — Phase 2
    src/core/HandSeparator.cpp
    # Western Brain — Phase 2
    src/western/KeyDetector.cpp
    src/western/VoiceLeading.cpp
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

if(SAMVAD_ENABLE_JSON)
    target_link_libraries(samvad_core PUBLIC nlohmann_json::nlohmann_json)
    target_compile_definitions(samvad_core PUBLIC SAMVAD_HAS_JSON=1)
endif()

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
# Analysis Library — samvad_analysis (Phase 3)
# ============================================================================
add_library(samvad_analysis STATIC
    # Phase 3.1 — File Analysis Engine
    src/analysis/MidiFileAnalyzer.cpp
    src/analysis/AudioFileAnalyzer.cpp
    src/analysis/TempoAnalyzer.cpp
    src/analysis/StructuralAnalyzer.cpp
    # Phase 3.4 — Confidence Scoring
    src/analysis/ConfidenceScorer.cpp
)

target_include_directories(samvad_analysis PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(samvad_analysis PUBLIC
    samvad_core
    juce::juce_audio_formats
)

if(SAMVAD_ENABLE_JSON)
    target_link_libraries(samvad_analysis PUBLIC nlohmann_json::nlohmann_json)
endif()

# ============================================================================
# Transcription Library — samvad_transcription (Phase 4 — Exact Note Pipeline)
# ============================================================================
add_library(samvad_transcription STATIC
    # Stage 1: Polyphonic transcription (ONNX / fallback)
    src/transcription/AudioTranscriber.cpp
    # Stage 2: Harmonic bed extraction
    src/transcription/HarmonicBedExtractor.cpp
    # Stage 3: Microtonal / Indian Brain
    src/transcription/MicrotonalAnalyzer.cpp
    # Exports
    src/transcription/MidiExporter.cpp
    src/transcription/AnalysisJsonExporter.cpp
    # Pipeline coordinator
    src/transcription/ExactNotePipeline.cpp
)

target_include_directories(samvad_transcription PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(samvad_transcription PUBLIC
    samvad_analysis
    juce::juce_audio_formats
    juce::juce_audio_basics
    juce::juce_core
)

if(SAMVAD_ENABLE_JSON)
    target_link_libraries(samvad_transcription PUBLIC nlohmann_json::nlohmann_json)
    target_compile_definitions(samvad_transcription PUBLIC SAMVAD_HAS_JSON=1)
endif()

if(SAMVAD_ENABLE_ONNX)
    target_link_libraries(samvad_transcription PUBLIC onnxruntime)
    target_compile_definitions(samvad_transcription PUBLIC SAMVAD_HAS_ONNX=1)
endif()

# ============================================================================
# Console Application — samvad_cli (Phase 1 test app)
# ============================================================================
add_executable(samvad_cli
    src/app/main.cpp
)

target_link_libraries(samvad_cli PRIVATE samvad_core samvad_analysis samvad_transcription)

# ============================================================================
# UI Library — samvad_ui (Phase 3.5)
# ============================================================================
add_library(samvad_ui STATIC
    src/ui/ChordDisplay.cpp
    src/ui/RagaDisplay.cpp
    src/ui/ConfidenceMeter.cpp
    src/ui/ForbiddenNoteWarning.cpp
    src/ui/PianoKeysDisplay.cpp
    src/ui/JamStationComponent.cpp
    # Phase 4 — DAW-style timeline
    src/ui/TimelineView.cpp
)

target_include_directories(samvad_ui PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(samvad_ui PUBLIC
    samvad_core
    samvad_analysis
    samvad_transcription
    juce::juce_gui_basics
    juce::juce_gui_extra
)

target_compile_definitions(samvad_ui PUBLIC
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_USE_DARK_SPLASH_SCREEN=0
    JUCE_APPLICATION_NAME_STRING="\"SAMVAD Jam Station\""
    JUCE_APPLICATION_VERSION_STRING="\"0.1.0\""
    JUCE_IGNORE_DEPRECATED_CODE=1
)

# Suppress MSVC C4996 deprecated-declaration warnings from JUCE 8 Font API
if(MSVC)
    target_compile_options(samvad_ui PRIVATE /wd4996)
endif()

# ============================================================================
# Jam Station — samvad_jam (Phase 3.5 — GUI Application)
# ============================================================================
juce_add_gui_app(samvad_jam
    PRODUCT_NAME     "SAMVAD Jam Station"
    VERSION          "${PROJECT_VERSION}"
    COMPANY_NAME     "SAMVAD"
    BUNDLE_ID        "com.samvad.jamstation"
)

target_sources(samvad_jam PRIVATE
    src/app/JamStationApp.cpp
)

target_link_libraries(samvad_jam PRIVATE
    samvad_ui
)

target_compile_definitions(samvad_jam PRIVATE
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_USE_DARK_SPLASH_SCREEN=0
)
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
    # Phase 2 tests
    tests/indian/test_raga_database.cpp
    tests/indian/test_gamaka_detector.cpp
    tests/core/test_hand_separator.cpp
    tests/western/test_key_detector.cpp
    # Phase 3 tests
    tests/analysis/test_midi_file_analyzer.cpp
    tests/analysis/test_confidence_scorer.cpp
    tests/analysis/test_tempo_analyzer.cpp
    tests/analysis/test_structural_analyzer.cpp
)

target_link_libraries(samvad_tests PRIVATE
    samvad_core
    samvad_analysis
    Catch2::Catch2WithMain
)

catch_discover_tests(samvad_tests)

# ============================================================================
# Install
# ============================================================================
install(TARGETS samvad_cli RUNTIME DESTINATION bin)
install(TARGETS samvad_jam
    RUNTIME DESTINATION bin
    BUNDLE  DESTINATION .
)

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
message(STATUS "  Targets:       samvad_cli  samvad_jam  samvad_tests")
message(STATUS "  ONNX Runtime:  ${SAMVAD_ENABLE_ONNX}")
message(STATUS "====================================")
message(STATUS "")
