add_executable(hangul_tests hangul_tests.cpp)
target_link_libraries(hangul_tests PRIVATE hangul_composer)
add_test(NAME hangul_composer COMMAND hangul_tests)
