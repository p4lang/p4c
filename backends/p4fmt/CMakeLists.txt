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

if (ENABLE_GTESTS)
    add_executable(p4fmt-source-tests tests/source_test.cpp formatTokens.cpp syntaxRecovery.cpp preprocessor.cpp)
    target_link_libraries(p4fmt-source-tests PRIVATE gtest_main)
    add_test(NAME p4fmt-source-tokens COMMAND p4fmt-source-tests)
endif ()
