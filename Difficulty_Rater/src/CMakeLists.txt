cmake_minimum_required(VERSION 3.10)
project(Difficulty_Rater)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build." FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES
    main.cpp
    DifficultyRater.cpp
)

add_executable(difficulty_rater ${SOURCES})

if(MSVC)
    target_compile_options(difficulty_rater PRIVATE /O2)
else()
    target_compile_options(difficulty_rater PRIVATE -O3 -march=native)
endif()
