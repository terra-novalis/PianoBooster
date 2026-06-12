cmake_minimum_required(VERSION 3.5)
if(COMMAND cmake_policy)
    cmake_policy(SET CMP0003 NEW)
endif(COMMAND cmake_policy)

# set project's name
PROJECT( pianobooster )

option(BUILD_TESTS "Build the unit tests (run with ctest)" ON)
if(BUILD_TESTS)
    enable_testing()
endif()

ADD_SUBDIRECTORY(src build)
