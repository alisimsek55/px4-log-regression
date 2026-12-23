cmake_minimum_required(VERSION 3.20)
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

enable_testing()
add_test(NAME unit COMMAND unit_tests ${CMAKE_SOURCE_DIR}/data)

function(add_verdict_test name log limit code text)
  add_test(NAME ${name} COMMAND ${CMAKE_COMMAND} -DTOOL=$<TARGET_FILE:course_check>
    -DLOG=${CMAKE_SOURCE_DIR}/${log}.csv -DLIMIT=${limit} -DCODE=${code} -DTEXT=${text}
    -P ${CMAKE_SOURCE_DIR}/tests/expect_exit_code.cmake)
endfunction()
add_verdict_test(reference_passes data/reference_cf50ecf41b ${LIMIT_DEG} 0 PASS)
add_verdict_test(patched_passes data/v1.18.0_patched ${LIMIT_DEG} 0 PASS)
add_verdict_test(bug_is_caught data/v1.18.0_unpatched ${LIMIT_DEG} 1 FAIL)
add_verdict_test(missing_file_is_an_error data/missing ${LIMIT_DEG} 2 error)
add_verdict_test(bad_limit_is_an_error data/v1.18.0_patched 5deg 2 error)
add_verdict_test(short_log_is_an_error tests/one_sample ${LIMIT_DEG} 2 error)
