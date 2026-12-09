add_library(hangul_composer STATIC hangul.cpp)
target_include_directories(hangul_composer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(WIN32)
    add_library(mzimeko SHARED ime.cpp mzimeko.def)
    target_link_libraries(mzimeko PRIVATE hangul_composer imm32)
    target_compile_definitions(mzimeko PRIVATE UNICODE _UNICODE WINVER=0x0601 _WIN32_WINNT=0x0601)
    set_target_properties(mzimeko PROPERTIES PREFIX "" SUFFIX "" OUTPUT_NAME "mzimeko.ime")
endif()
