cmake_minimum_required(VERSION 3.16)
project(px4_log_regression CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wpedantic -Wshadow)

option(SANITIZE "Build with address and undefined behaviour sanitizers" OFF)
if(SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all)
  add_link_options(-fsanitize=address,undefined)
endif()

add_library(check src/csv_log.cpp src/course_check.cpp)
target_include_directories(check PUBLIC src)
add_executable(course_check src/main.cpp)
target_link_libraries(course_check check)
add_executable(unit_tests tests/test_course_check.cpp)
target_link_libraries(unit_tests check)

# See "Why 5 degrees" in the README.
set(LIMIT_DEG 5 CACHE STRING "Largest allowed course error in degrees")
set(DATA ${CMAKE_SOURCE_DIR}/data)

enable_testing()
add_test(NAME unit COMMAND unit_tests)
foreach(log reference_cf50ecf41b v1.18.0_patched)
  add_test(NAME ${log}_passes COMMAND course_check ${DATA}/${log}.csv ${LIMIT_DEG})
endforeach()

# These must fail in one specific way. An input error (2) must not count as catching the bug (1).
function(add_exit_code_test name code)
  string(JOIN " " args ${ARGN})
  add_test(NAME ${name} COMMAND sh -c "$<TARGET_FILE:course_check> ${args}; test $? -eq ${code}")
endfunction()
add_exit_code_test(v1.18.0_is_caught 1 ${DATA}/v1.18.0_unpatched.csv ${LIMIT_DEG})
add_exit_code_test(missing_file_is_an_error 2 ${DATA}/missing.csv ${LIMIT_DEG})
add_exit_code_test(bad_limit_is_an_error 2 ${DATA}/v1.18.0_patched.csv 5deg)
