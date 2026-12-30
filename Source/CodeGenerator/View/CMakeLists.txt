add_library(CodeGeneratorView STATIC)
target_link_libraries(CodeGeneratorView PUBLIC
    CodeGeneratorCore
)

target_include_directories(CodeGeneratorView PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../..)

set(CodeGeneratorView_SOURCES
    Console/CommandLineOptions.h
    Console/CommandLineParser.cpp
    Console/CommandLineParser.h
    Console/ConsoleApplication.cpp
    Console/ConsoleApplication.h
    Console/ConsoleEncoding.cpp
    Console/ConsoleEncoding.h
    Console/ConsoleLogHandler.cpp
    Console/ConsoleLogHandler.h
)

target_sources(CodeGeneratorView PRIVATE ${CodeGeneratorView_SOURCES})
