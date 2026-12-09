cmake_minimum_required(VERSION 3.16)
cmake_policy(SET CMP0091 NEW)
project(mzimeko VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Keep Windows binaries independent of an installed Visual C++ runtime.
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# set output directory (build32/ and build64/)
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(CMAKE_BINARY_DIR ${CMAKE_SOURCE_DIR}/build64)
else()
    set(CMAKE_BINARY_DIR ${CMAKE_SOURCE_DIR}/build32)
endif()
set(EXECUTABLE_OUTPUT_PATH ${CMAKE_BINARY_DIR})
set(LIBRARY_OUTPUT_PATH ${CMAKE_BINARY_DIR})

# Unicode support
add_definitions(-DUNICODE -D_UNICODE)

include(CTest)
add_subdirectory(src)

if(BUILD_TESTING)
    add_subdirectory(test)
endif()
