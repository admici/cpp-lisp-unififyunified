cmake_minimum_required(VERSION 3.20)
project(lisp LANGUAGES CXX)

add_executable(lisp lisp.cpp)
set_target_properties(lisp PROPERTIES
    CXX_STANDARD 11
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)

include(CTest)
if(BUILD_TESTING)
    function(add_lisp_test name input expected_output expected_exit)
        add_test(NAME "${name}" COMMAND "${CMAKE_COMMAND}"
            "-DLISP=$<TARGET_FILE:lisp>"
            "-DINPUT=${input}"
            "-DEXPECTED=${expected_output}"
            "-DEXPECTED_EXIT=${expected_exit}"
            "-DEXPECTED_ERROR=${ARGN}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/RunLispTest.cmake"
        )
        set_tests_properties("${name}" PROPERTIES TIMEOUT 10)
    endfunction()

    # Preserve the original order and run both files in the same interpreter.
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS tests.lisp tests_extra.lisp)
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/tests.lisp" basic_tests)
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/tests_extra.lisp" extra_tests)
    set(full_input "${CMAKE_CURRENT_BINARY_DIR}/coursework_tests.lisp")
    file(WRITE "${full_input}" "${basic_tests}\n${extra_tests}")
    set(test_dir "${CMAKE_CURRENT_SOURCE_DIR}/tests")

    add_lisp_test(coursework_tests "${full_input}" "${CMAKE_CURRENT_SOURCE_DIR}/expected.txt" 0)
    add_lisp_test(report_examples "${test_dir}/report_examples.lisp" "${test_dir}/report_examples.out" 0)
    add_lisp_test(callback_bindings "${test_dir}/callback_bindings.lisp" "${test_dir}/callback_bindings.out" 0)
    add_lisp_test(parse_error "${test_dir}/parse_error.lisp" "" 1 "${test_dir}/parse_error.err")
endif()
