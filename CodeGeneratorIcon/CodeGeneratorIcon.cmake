# Before the guard, because every folder that includes this file needs the variable.
set(CODE_GENERATOR_ICON_DIR ${CMAKE_CURRENT_LIST_DIR})
include_guard(GLOBAL)

# Adds icon, manifest and version information to the program, from the VERSION_* properties of the target.
function(code_generator_tool_apply_version target)
    get_target_property(VERSION_MAJOR ${target} VERSION_MAJOR)
    get_target_property(VERSION_MINOR ${target} VERSION_MINOR)
    get_target_property(VERSION_REVISION ${target} VERSION_REVISION)
    get_target_property(VERSION_ORGANIZATION ${target} VERSION_ORGANIZATION)
    get_target_property(VERSION_PRODUCT ${target} VERSION_PRODUCT)
    get_target_property(VERSION_DESCRIPTION ${target} VERSION_DESCRIPTION)
    get_target_property(VERSION_COPYRIGHT ${target} VERSION_COPYRIGHT)
    get_target_property(VERSION_FILE_NAME ${target} VERSION_FILE_NAME)
    if(WIN32)
        # The values are filled in by CMake and not passed as definitions, because windres
        # (gcc) cannot handle strings with spaces and joined strings.
        set(VERSION_ICON_FILE ${CODE_GENERATOR_ICON_DIR}/EstinoLogo.ico)
        set(VERSION_MANIFEST_FILE ${CODE_GENERATOR_ICON_DIR}/CodeGenerator.manifest)
        if(MSVC)
            # The linker creates a manifest itself, CMake merges this one into it.
            set(VERSION_MANIFEST_RESOURCE "")
            target_sources(${target} PRIVATE ${VERSION_MANIFEST_FILE})
        else()
            # 1 = manifest of a program, 24 = resource type of manifests (RT_MANIFEST).
            set(VERSION_MANIFEST_RESOURCE "1 24 \"${VERSION_MANIFEST_FILE}\"")
        endif()
        set(RESOURCE_FILE ${CMAKE_CURRENT_BINARY_DIR}/${target}.rc)
        configure_file(${CODE_GENERATOR_ICON_DIR}/CodeGeneratorIcon.rc.in ${RESOURCE_FILE} @ONLY)
        target_sources(${target} PRIVATE ${RESOURCE_FILE})
    endif()
endfunction()

function(code_generator_tool_define_file_name target base)
    if(WIN32)
        set_target_properties(${target} PROPERTIES VERSION_FILE_NAME "${base}.exe")
    else()
        set_target_properties(${target} PROPERTIES VERSION_FILE_NAME "${base}")
    endif()
endfunction()
