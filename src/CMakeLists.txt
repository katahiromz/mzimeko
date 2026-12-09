add_library(hangul_composer STATIC hangul.cpp hanja.cpp)
target_include_directories(hangul_composer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(WIN32)
    add_library(mzimeko SHARED ime.cpp mzimeko.def)
    target_link_libraries(mzimeko PRIVATE hangul_composer imm32)
    target_compile_definitions(mzimeko PRIVATE UNICODE _UNICODE WINVER=0x0601 _WIN32_WINNT=0x0601)
    set_target_properties(mzimeko PROPERTIES PREFIX "" SUFFIX "" OUTPUT_NAME "mzimeko.ime")

    add_executable(ime_setup WIN32 ime_setup.cpp)
    target_link_libraries(ime_setup PRIVATE imm32 shell32 advapi32 user32)
    target_compile_definitions(ime_setup PRIVATE UNICODE _UNICODE WINVER=0x0601 _WIN32_WINNT=0x0601)
endif()
