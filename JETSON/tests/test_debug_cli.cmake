string(REPEAT "x" 160 long_command)
set(input_file "${CMAKE_CURRENT_BINARY_DIR}/debug_cli_input.txt")
string(RANDOM LENGTH 12 ALPHABET 0123456789abcdef test_id)
set(test_home "${CMAKE_CURRENT_BINARY_DIR}/debug_cli_home_${test_id}")
file(MAKE_DIRECTORY "${test_home}")
file(WRITE "${input_file}" "help\n time \nunknown\n${long_command}\nlog comm\nlog call\nlog error\nlog rx-error\nexit\ntime\n")

execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env "HOME=${test_home}" "${CLI_EXECUTABLE}"
    INPUT_FILE "${input_file}"
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error_output
    RESULT_VARIABLE result
    TIMEOUT 5
)

if(NOT "${result}" STREQUAL "0")
    message(FATAL_ERROR "CLI failed: ${result}\n${output}\n${error_output}")
endif()

if(NOT IS_DIRECTORY "${test_home}/log/jetson" OR
   NOT IS_DIRECTORY "${test_home}/log/stm" OR
   error_output MATCHES "Logger initialization failed")
    message(FATAL_ERROR "Log directory initialization failed\n${error_output}")
endif()

if(NOT EXPECT_DEBUG_CLI)
    if(output MATCHES "CORA Jetson Debug CLI|cora> |CLI closed\\.")
        message(FATAL_ERROR "Debug CLI must not run outside Debug\n${output}")
    endif()
    file(GLOB log_files "${test_home}/log/jetson/*.jsonl")
    if(log_files)
        message(FATAL_ERROR "Release must not generate CLI test logs")
    endif()
    return()
endif()

foreach(expected "CORA Jetson Debug CLI" "cora> " "Commands:"
                 "Unknown command" "Invalid command or command too long" "CLI closed.")
    string(FIND "${output}" "${expected}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Missing expected CLI output: ${expected}\n${output}")
    endif()
endforeach()

string(REGEX MATCHALL "timeMs=[0-9]+, timeBase=2" timestamps "${output}")
list(LENGTH timestamps timestamp_count)
if(NOT timestamp_count EQUAL 1)
    message(FATAL_ERROR "Expected one time command before exit\n${output}\n${error_output}")
endif()

file(GLOB log_files "${test_home}/log/jetson/*.jsonl")
list(SORT log_files)
set(records)
foreach(log_file IN LISTS log_files)
    file(STRINGS "${log_file}" file_records)
    list(APPEND records ${file_records})
endforeach()
list(LENGTH records record_count)
if(NOT record_count EQUAL 4 OR error_output MATCHES "Log write|Logger shutdown")
    message(FATAL_ERROR "Expected four saved logs\n${error_output}")
endif()

function(check_field record expected)
    string(JSON actual GET "${record}" ${ARGN})
    if(NOT "${actual}" STREQUAL "${expected}")
        message(FATAL_ERROR "Invalid log field ${ARGN}: ${actual}, expected ${expected}")
    endif()
endfunction()

list(GET records 0 comm_record)
list(GET records 1 call_record)
list(GET records 2 error_record)
list(GET records 3 rx_error_record)
foreach(record IN LISTS records)
    check_field("${record}" "jetson-01" deviceId)
    check_field("${record}" "debug_cli" module)
    check_field("${record}" "2" timeBase)
endforeach()
check_field("${comm_record}" "0" logType)
check_field("${comm_record}" "7" packet seq)
check_field("${comm_record}" "33" packet pktType)
check_field("${comm_record}" "1" packet direction)
check_field("${call_record}" "1" logType)
check_field("${call_record}" "1" callPhase)
check_field("${call_record}" "TestCallLog" function)
check_field("${error_record}" "2" logType)
check_field("${error_record}" "debug_error_test: \"quote\" \\ path\nnext" message)
string(JSON packet_type TYPE "${error_record}" packet)
check_field("${rx_error_record}" "2" logType)
check_field("${rx_error_record}" "2" packet direction)
string(JSON seq_type TYPE "${rx_error_record}" packet seq)
string(JSON pkt_type TYPE "${rx_error_record}" packet pktType)
string(JSON ref_seq_type TYPE "${comm_record}" packet refSeq)
string(JSON ref_pkt_type TYPE "${comm_record}" packet refPktType)
if(NOT packet_type STREQUAL "NULL" OR NOT seq_type STREQUAL "NULL" OR NOT pkt_type STREQUAL "NULL" OR
   NOT ref_seq_type STREQUAL "NULL" OR NOT ref_pkt_type STREQUAL "NULL")
    message(FATAL_ERROR "Missing packet or seq must serialize as JSON null")
endif()

foreach(record IN ITEMS "${comm_record}" "${rx_error_record}")
    foreach(field hasPktType hasSeq hasRefSeq)
        string(JSON field_value ERROR_VARIABLE field_error GET "${record}" packet "${field}")
        if(field_error STREQUAL "NOTFOUND")
            message(FATAL_ERROR "Redundant JSON field must be absent: ${field}")
        endif()
    endforeach()
endforeach()

file(WRITE "${input_file}" "log call\n")
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env "HOME=${test_home}" "${CLI_EXECUTABLE}"
    INPUT_FILE "${input_file}"
    OUTPUT_VARIABLE eof_output
    ERROR_VARIABLE eof_error
    RESULT_VARIABLE eof_result
    TIMEOUT 5
)

if(NOT "${eof_result}" STREQUAL "0" OR NOT eof_output MATCHES "CLI closed\\." OR eof_error MATCHES "Log write|Logger shutdown")
    message(FATAL_ERROR "CLI did not exit cleanly on EOF\n${eof_output}\n${eof_error}")
endif()

file(GLOB log_files "${test_home}/log/jetson/*.jsonl")
set(total_count 0)
foreach(log_file IN LISTS log_files)
    file(STRINGS "${log_file}" file_records)
    list(LENGTH file_records file_count)
    math(EXPR total_count "${total_count} + ${file_count}")
endforeach()
if(NOT total_count EQUAL 5)
    message(FATAL_ERROR "Expected logs to accumulate across process restarts")
endif()
