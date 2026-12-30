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
option(CODE_GENERATOR_BUILD_VIEWER "Build the viewer, needs Qt 6.5 and the compiler Qt was built with" OFF)

# Every module is only added here, a module links the targets it needs.
add_subdirectory(Source/Extern)
add_subdirectory(Source/VmmParser)
add_subdirectory(Source/CodeGenerator/Core)
add_subdirectory(Source/CodeGenerator/View)
add_subdirectory(Source)

if(CODE_GENERATOR_BUILD_VIEWER)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Svg Widgets)
    # Another GCC than the one of Qt only fails later, with errors that are hard to understand.
    set(QT_CONFIG_FILE ${QT6_INSTALL_PREFIX}/mkspecs/qconfig.pri)
    if(MINGW AND EXISTS ${QT_CONFIG_FILE})
        file(STRINGS ${QT_CONFIG_FILE} QT_GCC_VERSION REGEX "^QT_GCC_MAJOR_VERSION")
        string(REGEX REPLACE "[^0-9]" "" QT_GCC_VERSION "${QT_GCC_VERSION}")
        string(REGEX MATCH "^[0-9]+" USED_GCC_VERSION ${CMAKE_CXX_COMPILER_VERSION})
        if(QT_GCC_VERSION AND NOT QT_GCC_VERSION EQUAL USED_GCC_VERSION)
            message(FATAL_ERROR "The viewer needs GCC ${QT_GCC_VERSION}, with which Qt was built, but the compiler is "
                    "GCC ${CMAKE_CXX_COMPILER_VERSION} (${CMAKE_CXX_COMPILER}). Set the compiler of Qt, see README.")
        endif()
    endif()
    add_subdirectory(Source/CodeGenerator/View/Gui)
    add_subdirectory(Source/Viewer)
endif()

if(CODE_GENERATOR_BUILD_TESTS)
    enable_testing()
    include(GoogleTest)
    add_subdirectory(Source/VmmParserTest)
    add_subdirectory(Source/CodeGeneratorTest)
endif()

install(TARGETS CodeGenerator RUNTIME DESTINATION .)
