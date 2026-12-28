string(RANDOM LENGTH 12 ALPHABET 0123456789abcdef test_id)
set(test_home "${CMAKE_CURRENT_BINARY_DIR}/logger_async_home_${test_id}")
file(MAKE_DIRECTORY "${test_home}")

execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env "HOME=${test_home}" "${ASYNC_EXECUTABLE}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error_output
    TIMEOUT 15
)
if(NOT "${result}" STREQUAL "0" OR NOT error_output MATCHES "dropped=1, writeFailed=0, pending=0, workerFailed=0")
    message(FATAL_ERROR "Async test failed: ${result}\n${output}\n${error_output}")
endif()

file(GLOB log_files "${test_home}/log/jetson/*.jsonl")
set(messages)
foreach(log_file IN LISTS log_files)
    file(STRINGS "${log_file}" records)
    foreach(record IN LISTS records)
        string(JSON device_id GET "${record}" deviceId)
        string(JSON log_type GET "${record}" logType)
        string(JSON log_message GET "${record}" message)
        string(JSON link_id GET "${record}" packet linkId)
        if(NOT device_id STREQUAL "async-test" OR NOT log_type STREQUAL "2" OR
           NOT log_message MATCHES "^thread-([0-3])-log-([0-9]+)$")
            message(FATAL_ERROR "Unexpected async record: ${record}")
        endif()
        set(thread_index "${CMAKE_MATCH_1}")
        set(log_index "${CMAKE_MATCH_2}")
        if(NOT link_id STREQUAL "test-link-${thread_index}" OR log_index GREATER_EQUAL 32)
            message(FATAL_ERROR "Invalid copied packet or message: ${record}")
        endif()
        list(APPEND messages "${log_message}")
    endforeach()
endforeach()

list(LENGTH messages message_count)
list(REMOVE_DUPLICATES messages)
list(LENGTH messages unique_count)
if(NOT message_count EQUAL 128 OR NOT unique_count EQUAL 128)
    message(FATAL_ERROR "Expected 128 unique saved records, got ${message_count}/${unique_count}")
endif()
