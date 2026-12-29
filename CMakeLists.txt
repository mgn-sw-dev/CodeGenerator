cmake_minimum_required(VERSION 3.19)
project(CodeGenerator LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX ${CMAKE_CURRENT_LIST_DIR}/_PACKAGE/CodeGenerator CACHE PATH "Install folder" FORCE)
endif()

# Every module is only added here, a module links the targets it needs.
add_subdirectory(CodeGeneratorIcon)
add_subdirectory(Source/Extern)
add_subdirectory(Source/OptiScan/Parser)
add_subdirectory(Source/OptiScan/Core)
add_subdirectory(Source/OptiScan/View)
add_subdirectory(Source)

install(TARGETS CodeGenerator RUNTIME DESTINATION .)
