# cmake -DTOOL=... -DLOG=... -DLIMIT=... -DCODE=... -DTEXT=... -P expect_exit_code.cmake
# Checks the printed verdict too, so a crash that happens to return the same code is not accepted.
execute_process(COMMAND ${TOOL} ${LOG} ${LIMIT} RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
message("${out}${err}")
if(NOT code STREQUAL CODE OR NOT "${out}${err}" MATCHES "^${TEXT}")
  message(FATAL_ERROR "expected exit code ${CODE} and '${TEXT}', got exit code ${code}")
endif()
