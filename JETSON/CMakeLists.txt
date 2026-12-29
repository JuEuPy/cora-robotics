cmake_minimum_required(VERSION 3.28)
project(cora_jetson LANGUAGES C)

find_package(Threads REQUIRED)

add_subdirectory(
    ${CMAKE_CURRENT_SOURCE_DIR}/../common
    ${CMAKE_CURRENT_BINARY_DIR}/common
)

add_library(cora_jetson_logger_port STATIC
    src/logger_port.c
)

target_include_directories(cora_jetson_logger_port PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/../common/Inc
)

target_compile_features(cora_jetson_logger_port PUBLIC c_std_11)
target_link_libraries(cora_jetson_logger_port PRIVATE Threads::Threads)

add_executable(cora_jetson
    main.c
)
target_sources(cora_jetson PRIVATE
    "$<$<CONFIG:Debug>:${CMAKE_CURRENT_SOURCE_DIR}/src/debug_cli.c>"
)
target_compile_definitions(cora_jetson PRIVATE
    $<$<CONFIG:Debug>:CORA_DEBUG_CLI_ENABLED=1>
)
target_link_libraries(cora_jetson PRIVATE cora_logger cora_jetson_logger_port cora_protocol)

add_executable(test_logger_port tests/test_logger_port.c)
target_link_libraries(test_logger_port PRIVATE cora_jetson_logger_port)

add_executable(test_logger_async tests/test_logger_async.c)
target_link_libraries(test_logger_async PRIVATE cora_logger cora_jetson_logger_port Threads::Threads)

foreach(target cora_logger cora_protocol cora_jetson_logger_port cora_jetson test_logger_port test_logger_async)
    set_target_properties(${target} PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS ON
    )
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wshadow -Wconversion)
endforeach()

if(NOT CMAKE_CROSSCOMPILING)
    enable_testing()
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_executable(test_drive_pty tests/test_drive_pty.c)
        target_link_libraries(test_drive_pty PRIVATE cora_protocol util)
        target_compile_options(test_drive_pty PRIVATE -Wall -Wextra -Wshadow -Wconversion)
        add_test(NAME drive_pty COMMAND test_drive_pty)
        add_test(NAME mode_retry_pty COMMAND test_drive_pty mode-retry)
        add_test(NAME mode_timeout_pty COMMAND test_drive_pty mode-timeout)
        add_test(NAME estop_retry_pty COMMAND test_drive_pty estop-retry)
        add_test(NAME estop_wrap_pty COMMAND test_drive_pty estop-wrap)
        add_test(NAME status_before_ack_pty COMMAND test_drive_pty status-before-ack)
        add_test(NAME consecutive_pty COMMAND test_drive_pty consecutive)
        set_tests_properties(drive_pty mode_retry_pty mode_timeout_pty estop_retry_pty
                             estop_wrap_pty status_before_ack_pty consecutive_pty PROPERTIES TIMEOUT 5)
    endif()
    add_executable(test_protocol_frame tests/test_protocol_frame.c)
    target_link_libraries(test_protocol_frame PRIVATE cora_protocol)
    add_test(NAME protocol_frame COMMAND test_protocol_frame)
    add_executable(test_message_payload tests/test_message_payload.c)
    target_link_libraries(test_message_payload PRIVATE cora_protocol)
    add_test(NAME message_payload COMMAND test_message_payload)
    add_executable(test_payload_validation tests/test_payload_validation.c)
    target_link_libraries(test_payload_validation PRIVATE cora_protocol)
    add_test(NAME payload_validation COMMAND test_payload_validation)
    add_executable(test_drive_command tests/test_drive_command.c)
    target_link_libraries(test_drive_command PRIVATE cora_protocol)
    add_test(NAME drive_command COMMAND test_drive_command)
    add_test(NAME logger_port COMMAND test_logger_port)
    add_test(NAME logger_async
        COMMAND ${CMAKE_COMMAND}
                -DASYNC_EXECUTABLE=$<TARGET_FILE:test_logger_async>
                -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_logger_async.cmake
    )
    add_test(NAME debug_cli
        COMMAND ${CMAKE_COMMAND}
                -DCLI_EXECUTABLE=$<TARGET_FILE:cora_jetson>
                -DEXPECT_DEBUG_CLI=$<IF:$<CONFIG:Debug>,ON,OFF>
                -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_debug_cli.cmake
    )
endif()
