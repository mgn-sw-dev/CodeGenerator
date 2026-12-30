#pragma once

#include <CodeGenerator/Core/Generator/SystemGenerator.h>
#include <string>
#include <vector>

namespace CodeGenerator::Core::Workflow
{

    /** Everything created by the @ref GenerationWorkflow, nothing of it is written yet. */
    struct GenerationResult
    {
        std::vector<Generator::GeneratedFile> _files;
        /** Everything logged while generating. */
        std::string _log;
        std::string _logFileName;
        /** */
        GenerationResult() = default;
    };

}
