#pragma once

#include <CodeGenerator/Core/Workflow/GenerationSettings.h>
#include <filesystem>
#include <string>

namespace CodeGenerator::Core::Workflow
{

    /** Folders the generated files are written to. */
    class OutputFolders
    {
    public:
        /** For the source files of the firmware. */
        std::filesystem::path _firmware;
        /** For specification and log. */
        std::filesystem::path _specification;

        OutputFolders() = default;
        /** Sets the folders for the output mode in @p settings.
         *  @throw runtime_error if there is not exactly one firmware folder for
         *  @ref OutputMode::Project. */
        explicit OutputFolders(const GenerationSettings & settings);
    private:
        static inline const std::string FirmwareFolderPrefix = "Firmware";
        static inline const std::string GeneratedFolder = "Generated";
        static inline const std::string SourceFolder = "OptiScan";

        /** @param projectPath folder that contains the firmware folders.
         *  @throw runtime_error if there is no or more than one firmware with a folder for
         *  generated files. */
        static std::filesystem::path findFirmwareFolder(const std::filesystem::path & projectPath);
    };

}
