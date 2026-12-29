# Common source target for the parent platform's toolchain.
# Platform ports are linked by each application.
add_library(cora_logger STATIC
    logger/logger.c
)

target_include_directories(cora_logger PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(cora_logger PUBLIC c_std_11)

add_library(cora_protocol STATIC protocol/drive_command.c)
target_include_directories(cora_protocol PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
