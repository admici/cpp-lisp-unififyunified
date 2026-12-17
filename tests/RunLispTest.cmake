execute_process(
    COMMAND "${LISP}"
    INPUT_FILE "${INPUT}"
    OUTPUT_VARIABLE actual_output
    ERROR_VARIABLE actual_error
    RESULT_VARIABLE actual_exit
)

if(NOT "${actual_exit}" STREQUAL "${EXPECTED_EXIT}")
    message(FATAL_ERROR "Expected exit code ${EXPECTED_EXIT}, got ${actual_exit}.\n${actual_error}")
endif()

function(check_output stream actual expected_path)
    set(expected "")
    if(NOT "${expected_path}" STREQUAL "")
        file(READ "${expected_path}" expected)
    endif()
    # Allow the platform's line endings; preserve all other whitespace.
    string(REPLACE "\r\n" "\n" actual "${actual}")
    string(REPLACE "\r\n" "\n" expected "${expected}")
    if(NOT "${actual}" STREQUAL "${expected}")
        message(FATAL_ERROR "${stream} differs.\nExpected:\n${expected}\nActual:\n${actual}")
    endif()
endfunction()

check_output(stdout "${actual_output}" "${EXPECTED}")
check_output(stderr "${actual_error}" "${EXPECTED_ERROR}")
