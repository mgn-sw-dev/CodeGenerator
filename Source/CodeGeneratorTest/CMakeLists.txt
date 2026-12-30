add_executable(CodeGeneratorTest)

target_link_libraries(CodeGeneratorTest PRIVATE
    CodeGeneratorView
    gtest_main
)
target_include_directories(CodeGeneratorTest PRIVATE ${CMAKE_CURRENT_LIST_DIR}/..)
target_compile_definitions(CodeGeneratorTest PRIVATE
    CONFIG_SCHEMA_PATH="${CMAKE_SOURCE_DIR}/Test/ConfigSchema.json"
)

if(MINGW)
    # The tests need no dlls of gcc, so they also run outside of the IDE.
    target_link_options(CodeGeneratorTest PRIVATE -static)
endif()

set(CodeGeneratorTest_SOURCES
    Common/TestProject.cpp
    Common/TestProject.h
    Core/Common/FileSystemTest.cpp
    Core/Database/VmmSignalCheckTest.cpp
    Core/Json/JsonSchemaValidatorTest.cpp
    Core/Workflow/GenerationWorkflowTest.cpp
    View/Console/CommandLineParserTest.cpp
    View/Console/ConsoleApplicationTest.cpp
)

target_sources(CodeGeneratorTest PRIVATE ${CodeGeneratorTest_SOURCES})

# The tests are listed when they are run, not when they are built. The default timeout of 5 s
# is short for a new program on a busy computer.
gtest_discover_tests(CodeGeneratorTest TEST_PREFIX "CodeGeneratorTest." DISCOVERY_MODE PRE_TEST DISCOVERY_TIMEOUT 60)
