# Unit tests for the PianoBooster engine classes.
#
# Prefers a system Catch2 v3 (e.g. Arch's `catch2` package); falls back to
# FetchContent where the distro package is absent or still v2 (Ubuntu 22.04).

find_package(Catch2 3 QUIET)
if(Catch2_FOUND)
    message(STATUS "Tests: using system Catch2 ${Catch2_VERSION}")
else()
    message(STATUS "Tests: system Catch2 v3 not found, downloading via FetchContent")
    include(FetchContent)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.15.0
    )
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
endif()

# Engine sources under test. CQueue and CMidiEvent are header-only, but CBar
# reaches into CMidiFile for the pulses-per-quarter-note, which drags in the
# MIDI file reader and its support code (logging, Cfg statics).
set(TESTED_SRCS
    ../src/Bar.cpp
    ../src/MidiFile.cpp
    ../src/MidiTrack.cpp
    ../src/StavePosition.cpp
    ../src/Merge.cpp
    ../src/Util.cpp
    ../src/Cfg.cpp
)

add_executable(pianobooster_tests
    test_queue.cpp
    test_midi_event.cpp
    test_bar.cpp
    engine_stubs.cpp
    ${TESTED_SRCS}
)

target_include_directories(pianobooster_tests PRIVATE ../src)

# Widgets (not just Core) because Util.cpp uses QApplication::applicationDirPath;
# no QApplication instance is ever created while the tests run.
target_link_libraries(pianobooster_tests PRIVATE
    Catch2::Catch2WithMain
    ${QT_PACKAGE_NAME}::Core
    ${QT_PACKAGE_NAME}::Widgets
)

include(Catch)
catch_discover_tests(pianobooster_tests)
