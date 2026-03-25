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

if(MSVC)
    
    target_compile_options(17_Clue_Searcher PRIVATE /O2 /Oi /Ot /arch:AVX2 /GL)
    
    target_compile_definitions(17_Clue_Searcher PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    # GCC/Clang
    target_compile_options(17_Clue_Searcher PRIVATE -O3 -march=native -mavx2 -mpopcnt -mbmi -mbmi2 -funroll-loops -fomit-frame-pointer -DNDEBUG)
endif()

#Für solver
add_executable(solver unique.cpp solver.cpp)

if(MSVC)
    target_compile_options(solver PRIVATE /O2 /Oi /Ot /arch:AVX)
else()
    target_compile_options(solver PRIVATE -O3 -march=native -mavx2 -mpopcnt -mbmi -mbmi2)
endif()