cmake_minimum_required(VERSION 3.16)
project(mzimeko VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Unicode support
add_definitions(-DUNICODE -D_UNICODE)

include(CTest)
add_subdirectory(src)

if(BUILD_TESTING)
    add_subdirectory(test)
endif()
