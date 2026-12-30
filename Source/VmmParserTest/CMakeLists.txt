add_executable(VmmParserTest)

target_link_libraries(VmmParserTest PRIVATE
    VmmParser
    gtest_main
)
target_include_directories(VmmParserTest PRIVATE ${CMAKE_CURRENT_LIST_DIR}/..)

if(MINGW)
    # The tests need no dlls of gcc, so they also run outside of the IDE.
    target_link_options(VmmParserTest PRIVATE -static)
endif()

set(VmmParserTest_SOURCES
    A2l/A2lParserTest.cpp
    Common/TokenReaderUtilsTest.cpp
    Dbc/DbcParserTest.cpp
    Ldf/LdfParserTest.cpp
)

target_sources(VmmParserTest PRIVATE ${VmmParserTest_SOURCES})

# The tests are listed when they are run, not when they are built. The default timeout of 5 s
# is short for a new program on a busy computer.
gtest_discover_tests(VmmParserTest TEST_PREFIX "VmmParserTest." DISCOVERY_MODE PRE_TEST DISCOVERY_TIMEOUT 60)
