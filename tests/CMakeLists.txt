include_directories(../)

add_executable(SAMLIKE_TEST_EXE test.c)
target_link_libraries(SAMLIKE_TEST_EXE samlike)
add_test(SAMLIKE_TEST SAMLIKE_TEST_EXE)
