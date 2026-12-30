# Runs empennage_memory with a limit that it cannot meet, with one that it always meets, and with wrong values.
#   cmake -D PROGRAM=<empennage_memory> -P benchmarks/tests/check_memory_limit.cmake

function(expect_result expected_code expected_text)
  execute_process(COMMAND "${PROGRAM}" ${ARGN} RESULT_VARIABLE code OUTPUT_VARIABLE output ERROR_VARIABLE output TIMEOUT 60)
  if(NOT code STREQUAL expected_code OR NOT output MATCHES "${expected_text}")
    message(SEND_ERROR "empennage_memory ${ARGN}: expected the exit code ${expected_code} and the text "
      "\"${expected_text}\", got the exit code ${code} and:\n${output}")
  endif()
endfunction()

expect_result(2 "above the limit of 1 MB" software --limit 1)
expect_result(0 "not above the limit of 4000 MB" software --limit 4000)
foreach(value IN ITEMS 0 -1 10x 1000001 99999999999999999999)
  expect_result(1 "Usage:" software --limit ${value})
endforeach()
expect_result(1 "Usage:" software --limit)
expect_result(1 "Usage:" software --size 10)
expect_result(1 "Usage:" driver --limit 10)
