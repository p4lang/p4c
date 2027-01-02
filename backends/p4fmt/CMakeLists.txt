set(FMT_SRCS
    p4fmt.cpp
    options.cpp
    main.cpp
    formatTokens.cpp
    syntaxRecovery.cpp
    preprocessor.cpp
)

set(REFCHECK_SRCS
    refcheck.cpp
    options.cpp
    p4fmt.cpp
    formatTokens.cpp
    syntaxRecovery.cpp
    preprocessor.cpp
)

# p4fmt
add_executable(p4fmt ${FMT_SRCS})
target_link_libraries(p4fmt ${P4C_LIBRARIES} ${P4C_LIB_DEPS})
add_dependencies(p4fmt frontend)

add_test(NAME p4fmt_reject_preprocessor_options
  COMMAND ${CMAKE_COMMAND} -DP4FMT=$<TARGET_FILE:p4fmt>
          -P ${CMAKE_CURRENT_SOURCE_DIR}/test_preprocessor_options.cmake)

install (TARGETS p4fmt
  RUNTIME DESTINATION ${P4C_RUNTIME_OUTPUT_DIRECTORY})

add_custom_target(p4formatter
        COMMAND ${CMAKE_COMMAND} -E create_symlink ${CMAKE_CURRENT_BINARY_DIR}/p4fmt ${P4C_BINARY_DIR}/p4fmt
)

# p4fmt - reference checker
add_executable(checkfmt ${REFCHECK_SRCS})
target_link_libraries(checkfmt ${P4C_LIBRARIES} ${P4C_LIB_DEPS})

add_custom_target(p4refchecker
    COMMAND ${CMAKE_COMMAND} -E create_symlink ${CMAKE_CURRENT_BINARY_DIR}/checkfmt ${P4C_BINARY_DIR}/checkfmt
)

add_dependencies(p4c_driver p4formatter p4refchecker)

# p4fmt keeps both #ifdef branches (#6043), so check each branch with the preprocessor.
set(P4FMT_IFDEF_TEST ${CMAKE_CURRENT_SOURCE_DIR}/tests/issue6043)
add_test(NAME p4fmt-issue6043
  COMMAND checkfmt --fail-on-fallback --file ${P4FMT_IFDEF_TEST}.p4
          --reference-file ${P4FMT_IFDEF_TEST}.ref)
add_test(NAME p4fmt-issue6043-second-pass
  COMMAND checkfmt --fail-on-fallback --file ${P4FMT_IFDEF_TEST}.ref
          --reference-file ${P4FMT_IFDEF_TEST}.ref)
add_test(NAME p4fmt-issue6043-wide
  COMMAND ${CMAKE_C_COMPILER} -E -x c -Wno-comment -DWIDE ${P4FMT_IFDEF_TEST}.ref)
add_test(NAME p4fmt-issue6043-narrow
  COMMAND ${CMAKE_C_COMPILER} -E -x c -Wno-comment ${P4FMT_IFDEF_TEST}.ref)
set_tests_properties(p4fmt-issue6043-wide PROPERTIES
  PASS_REGULAR_EXPRESSION "typedef bit<16> Word;" FAIL_REGULAR_EXPRESSION "bit<8>")
set_tests_properties(p4fmt-issue6043-narrow PROPERTIES
  PASS_REGULAR_EXPRESSION "typedef bit<8> Word;" FAIL_REGULAR_EXPRESSION "bit<16>")

if (ENABLE_GTESTS)
    add_executable(p4fmt-source-tests tests/source_test.cpp formatTokens.cpp syntaxRecovery.cpp preprocessor.cpp)
    target_link_libraries(p4fmt-source-tests PRIVATE GTest::gtest_main)
    add_test(NAME p4fmt-source-tokens COMMAND p4fmt-source-tests)

    # Runs p4c's preprocessor command on the text before and after formatting.
    add_executable(p4fmt-preprocessor-tests tests/preprocessor_test.cpp p4fmt.cpp options.cpp
                   formatTokens.cpp syntaxRecovery.cpp preprocessor.cpp)
    target_link_libraries(p4fmt-preprocessor-tests PRIVATE ${P4C_LIBRARIES} ${P4C_LIB_DEPS}
                          GTest::gtest_main)
    add_test(NAME p4fmt-preprocessor COMMAND p4fmt-preprocessor-tests)
endif ()
