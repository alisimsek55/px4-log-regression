cmake_minimum_required(VERSION 3.16)
project(px4_log_regression CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wpedantic)

add_library(check src/csv_log.cpp src/course_check.cpp)
target_include_directories(check PUBLIC src)
add_executable(course_check src/main.cpp)
target_link_libraries(course_check check)
add_executable(unit_tests tests/test_course_check.cpp)
target_link_libraries(unit_tests check)

# The limit is explained in the README.
set(LIMIT_DEG 5 CACHE STRING "Largest allowed course error in degrees")

enable_testing()
add_test(NAME unit COMMAND unit_tests)
foreach(log reference_cf50ecf41b v1.18.0_patched)
  add_test(NAME ${log}_passes COMMAND course_check ${CMAKE_SOURCE_DIR}/data/${log}.csv ${LIMIT_DEG})
endforeach()
# The buggy release must be caught. Exit code 1 only: an input error (2) must not count.
add_test(NAME v1.18.0_is_caught COMMAND sh -c
  "$<TARGET_FILE:course_check> ${CMAKE_SOURCE_DIR}/data/v1.18.0_unpatched.csv ${LIMIT_DEG}; test $? -eq 1")
