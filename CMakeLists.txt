cmake_minimum_required(VERSION 3.19)
# The only place to set the version of the code generator, the parser has its own.
project(CodeGenerator VERSION 2.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX ${CMAKE_CURRENT_LIST_DIR}/_PACKAGE/CodeGenerator CACHE PATH "Install folder" FORCE)
endif()

option(CODE_GENERATOR_BUILD_TESTS "Build the unit tests of parser and code generator" ON)

# Every module is only added here, a module links the targets it needs.
add_subdirectory(Source/Extern)
add_subdirectory(Source/VmmParser)
add_subdirectory(Source/CodeGenerator/Core)
add_subdirectory(Source/CodeGenerator/View)
add_subdirectory(Source)

if(CODE_GENERATOR_BUILD_TESTS)
    enable_testing()
    include(GoogleTest)
    add_subdirectory(Source/VmmParserTest)
    add_subdirectory(Source/CodeGeneratorTest)
endif()

install(TARGETS CodeGenerator RUNTIME DESTINATION .)
