set(CMAKE_AUTOMOC ON)

add_library(CodeGeneratorViewGui STATIC)
target_link_libraries(CodeGeneratorViewGui PUBLIC
    CodeGeneratorCore
    Qt6::Svg
    Qt6::Widgets
)

target_include_directories(CodeGeneratorViewGui PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../../..)

set(CodeGeneratorViewGui_SOURCES
    CodeHighlighter.cpp
    CodeHighlighter.h
    FileCard.cpp
    FileCard.h
    FileWindow.cpp
    FileWindow.h
    GenerationTask.cpp
    GenerationTask.h
    GuiLogHandler.cpp
    GuiLogHandler.h
    LogLevel.h
    LogView.cpp
    LogView.h
    MainWindow.cpp
    MainWindow.h
    PathConverter.cpp
    PathConverter.h
    Theme.cpp
    Theme.h
)

target_sources(CodeGeneratorViewGui PRIVATE ${CodeGeneratorViewGui_SOURCES})
