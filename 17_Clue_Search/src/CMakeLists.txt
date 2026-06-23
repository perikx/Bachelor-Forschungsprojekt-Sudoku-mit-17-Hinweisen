cmake_minimum_required(VERSION 3.10)
project(17_Clue_Searcher)



if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    message(STATUS "Setting build type to Release as none was specified.")
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build." FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CheckIPOSupported)
check_ipo_supported(RESULT result OUTPUT output)

find_package(OpenMP REQUIRED)


include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../ED_Generator/src
)

# Define source files
set(SOURCES
    main.cpp
    Unavoidables_In_Band.cpp
    17_Clue_Searcher.cpp
    Uavsets.cpp
    unique.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../ED_Generator/src/First_Band_Generator.cpp
)

# Create Executable
add_executable(17_Clue_Searcher ${SOURCES})

# Link OpenMP
target_link_libraries(17_Clue_Searcher PRIVATE OpenMP::OpenMP_CXX)

# --- CPU Feature Detection ---
include(CheckCXXCompilerFlag)

# Detect AVX2 support
check_cxx_compiler_flag("-mavx2" COMPILER_SUPPORTS_AVX2)

# Check if CPU actually has AVX2 at configure time
if(COMPILER_SUPPORTS_AVX2)
    try_run(AVX2_RUN_RESULT AVX2_COMPILE_RESULT
        ${CMAKE_BINARY_DIR}/avx2_check
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/check_avx2.cpp
        COMPILE_DEFINITIONS -mavx2
    )
    if(AVX2_RUN_RESULT EQUAL 0 AND AVX2_COMPILE_RESULT)
        set(HAS_AVX2 TRUE)
    else()
        set(HAS_AVX2 FALSE)
    endif()
else()
    set(HAS_AVX2 FALSE)
endif()

# Set flags based on detected features
if(HAS_AVX2)
    message(STATUS "AVX2 detected — using AVX2 + BMI flags")
    set(ARCH_FLAGS -march=native -mavx2 -mpopcnt -mbmi -mbmi2)
else()
    message(STATUS "AVX2 NOT detected — falling back to AVX")
    set(ARCH_FLAGS -march=native -mavx -mpopcnt)
endif()

if(MSVC)

    target_compile_options(17_Clue_Searcher PRIVATE /O2 /Oi /Ot /arch:AVX2 /GL)

    target_compile_definitions(17_Clue_Searcher PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    # GCC/Clang — flags chosen automatically based on CPU
    target_compile_options(17_Clue_Searcher PRIVATE -O3 ${ARCH_FLAGS} -funroll-loops -fomit-frame-pointer -DNDEBUG)
endif()

#Für solver
add_executable(solver unique.cpp solver.cpp)

if(MSVC)
    target_compile_options(solver PRIVATE /O2 /Oi /Ot /arch:AVX)
else()
    target_compile_options(solver PRIVATE -O3 ${ARCH_FLAGS})
endif()

#Für MinLex Canonicalizer
add_executable(minlex minlex.cpp)

if(MSVC)
    target_compile_options(minlex PRIVATE /O2 /Oi /Ot /arch:AVX2)
else()
    target_compile_options(minlex PRIVATE -O3 ${ARCH_FLAGS} -funroll-loops)
endif()

#Für MinLex Puzzle Canonicalizer (handles empty cells)
add_executable(minlex_puzzle minlex_puzzle.cpp)

if(MSVC)
    target_compile_options(minlex_puzzle PRIVATE /O2 /Oi /Ot /arch:AVX2)
else()
    target_compile_options(minlex_puzzle PRIVATE -O3 ${ARCH_FLAGS} -funroll-loops)
endif()
