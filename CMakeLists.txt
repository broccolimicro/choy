# This module is included by the Bok root build.
set(sources
    bok/expand.cpp
    bok/instance.cpp
    bok/meta.cpp
    bok/params.cpp
    bok/pass.cpp
    bok/program.cpp
    bok/project.cpp
    bok/proto.cpp
    bok/symbol.cpp
    bok/term.cpp
    bok/type.cpp
)
add_library(bok_bok STATIC ${sources})
target_include_directories(bok_bok PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(bok_bok PUBLIC bok_boolean bok_parse bok_common)

if(BUILD_TESTING)
    set(test_sources
        tests/expand_test.cpp
        tests/program_test.cpp
        tests/symbol_test.cpp
    )
    if(test_sources)
        add_executable(bok_bok_test ${test_sources})
        target_include_directories(bok_bok_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
        target_link_libraries(bok_bok_test PRIVATE bok_bok bok_boolean bok_parse bok_common GTest::gtest_main)
        add_test(NAME bok COMMAND bok_bok_test)
    endif()
endif()
