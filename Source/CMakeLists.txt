include(${CMAKE_CURRENT_LIST_DIR}/../CodeGeneratorIcon/CodeGeneratorIcon.cmake)

add_executable(CodeGenerator)

target_link_libraries(CodeGenerator PRIVATE
        CodeGeneratorCore
        CodeGeneratorView
)
set_target_properties(CodeGenerator PROPERTIES
        # The program lies directly in the build folder, not in its subfolder Source.
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        VERSION_MAJOR ${CodeGenerator_VERSION_MAJOR}
        VERSION_MINOR ${CodeGenerator_VERSION_MINOR}
        VERSION_REVISION ${CodeGenerator_VERSION_PATCH}
        VERSION_ORGANIZATION "Estino"
        VERSION_PRODUCT "Code Generator Gen2"
        VERSION_DESCRIPTION "Estino Code Generator Gen2"
        VERSION_COPYRIGHT "(C) 2026"
)
code_generator_tool_define_file_name(CodeGenerator "CodeGenerator")
code_generator_tool_apply_version(CodeGenerator)

target_include_directories(CodeGenerator PRIVATE .)

if(MINGW)
    # The program needs no dlls of gcc. The release has no symbols, they are most of its size.
    target_link_options(CodeGenerator PRIVATE -static $<$<CONFIG:Release>:-s>)
endif()

set(CodeGenerator_SOURCES
        main.cpp
)

target_sources(CodeGenerator PRIVATE ${CodeGenerator_SOURCES})
