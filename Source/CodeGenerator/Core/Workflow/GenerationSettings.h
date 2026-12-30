#pragma once

#include <filesystem>

namespace CodeGenerator::Core::Workflow
{

    /** Everything the user can set for one run of the @ref GenerationWorkflow. */
    struct GenerationSettings
    {
        /** Selected can signals that another dbc of the bus defines differently are taken as
         *  defined in the signal list and logged as warning instead of being signal errors. */
        bool _acceptDbcDeviations = false;
        /** Implausible signal meta data (ranges, SNA/ERR/RES) is logged as warning. */
        bool _checkSignalMetaData = true;
        std::filesystem::path _configPath;
        /** Signals with signal errors (not found in their vmm, overlapping, defined differently
         *  in another dbc of the bus) are logged and dropped instead of stopping the generator. */
        bool _ignoreSignalErrors = false;
        /** Folder for the generated files, created if needed. */
        std::filesystem::path _outputPath;
        /** */
        GenerationSettings() = default;
    };

}
