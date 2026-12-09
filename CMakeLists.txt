cmake_minimum_required(VERSION 3.16)
project(mzimeko VERSION 1.0.0 LANGUAGES CXX)

include(CTest)
add_subdirectory(src)

if(BUILD_TESTING)
    add_subdirectory(test)
endif()
