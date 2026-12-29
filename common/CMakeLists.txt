# Common source target for the parent platform's toolchain.
# Platform ports are linked by each application.
add_library(cora_logger STATIC
    Src/logger/logger.c
)

target_include_directories(cora_logger PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Inc
)

target_compile_features(cora_logger PUBLIC c_std_11)

add_library(cora_protocol STATIC
    Src/protocol/drive_command.c
    Src/protocol/little_endian.c
    Src/protocol/message_payload.c
    Src/protocol/payload_validation.c
    Src/protocol/protocol_frame.c
)
target_include_directories(cora_protocol PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Inc)
