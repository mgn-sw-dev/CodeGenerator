add_executable(CodeGenerator)

target_link_libraries(CodeGenerator PRIVATE
        CodeGeneratorIcon
        OptiScanCore
        OptiScanView
)
set_target_properties(CodeGenerator PROPERTIES
        # The program lies directly in the build folder, not in its subfolder Source.
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        VERSION_MAJOR 0
        VERSION_MINOR 0
        VERSION_REVISION 0
        VERSION_ORGANIZATION "Estino"
        VERSION_PRODUCT "Code Generator Gen2"
        VERSION_DESCRIPTION "Estino Code Generator Gen2"
        VERSION_COPYRIGHT "(C) 2026"
)
code_generator_tool_define_file_name(CodeGenerator "CodeGenerator")
code_generator_tool_apply_version(CodeGenerator)

target_include_directories(CodeGenerator PRIVATE .)

set(CodeGenerator_SOURCES
        main.cpp
)

target_sources(CodeGenerator PRIVATE ${CodeGenerator_SOURCES})
