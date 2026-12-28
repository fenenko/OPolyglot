set(build_command "${CMAKE_COMMAND}" --build "${BUILD_BINARY_DIR}")

if(DEFINED CONFIG AND NOT "${CONFIG}" STREQUAL "")
    list(APPEND build_command --config "${CONFIG}")
endif()

execute_process(
    COMMAND ${build_command}
    RESULT_VARIABLE build_result
)

if(NOT "${build_result}" STREQUAL "0")
    if(EXISTS "${TRACE_FILE}")
        file(READ "${TRACE_FILE}" trace)
        message(STATUS "===== CMake trace =====\n${trace}")
    else()
        message(STATUS "The trace file was not found: ${TRACE_FILE}")
    endif()

    message(FATAL_ERROR "The build failed: ${build_result} ${BUILD_BINARY_DIR}")
endif()
