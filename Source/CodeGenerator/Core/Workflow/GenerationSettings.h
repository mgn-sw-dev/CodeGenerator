#pragma once

#include <filesystem>

namespace CodeGenerator::Core::Workflow
{

    /** Where the generated files are written to. */
    enum class OutputMode
    {
        /** All files into the folder Generated next to the config. */
        Generated,
        /** Default folders of a firmware project: source files into the only folder
         *  ../Firmware<name>/OptiScan/Generated seen from the config, specification and log next
         *  to the config. */
        Project,
        /** Source files and specification into the folders given by the user. */
        Custom
    };

    /** Everything the user can set for one run of the @ref GenerationWorkflow. */
    struct GenerationSettings
    {
        /** Selected can signals that another dbc of the bus defines differently are taken as
         *  defined in the signal list and logged as warning instead of being signal errors. */
        bool _acceptDbcDeviations = false;
        /** Implausible signal meta data (ranges, SNA/ERR/RES) is logged as warning. */
        bool _checkSignalMetaData = true;
        std::filesystem::path _configPath;
        /** Folder for the source files, only used by @ref OutputMode::Custom. */
        std::filesystem::path _customFirmwarePath;
        /** Folder for specification and log, only used by @ref OutputMode::Custom. */
        std::filesystem::path _customSpecificationPath;
        /** Signals with signal errors (not found in their vmm, overlapping, defined differently
         *  in another dbc of the bus) are logged and dropped instead of stopping the generator. */
        bool _ignoreSignalErrors = false;
        OutputMode _outputMode = OutputMode::Generated;
        /** If false everything is checked and generated, but not written. */
        bool _writeFiles = true;
        /** */
        GenerationSettings() = default;
    };

}
