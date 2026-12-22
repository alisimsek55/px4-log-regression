# cmake -DTOOL=... -DLOG=... -DLIMIT=... -DCODE=... -DTEXT=... -P expect_exit_code.cmake
# Checks the output too: a crash or sanitizer report can return the same code as a real verdict.
execute_process(COMMAND ${TOOL} ${LOG} ${LIMIT} RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
message("${out}${err}")
if(NOT code STREQUAL CODE OR NOT "${out}${err}" MATCHES "^${TEXT}"
   OR (CODE LESS 2 AND NOT err STREQUAL ""))
  message(FATAL_ERROR "expected exit code ${CODE} and '${TEXT}', got exit code ${code}")
endif()
