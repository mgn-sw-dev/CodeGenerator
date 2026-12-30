#pragma once

#include <CodeGenerator/Core/Workflow/GenerationSettings.h>

namespace CodeGenerator::View::Console
{
    /** What the user wants the program to do. */
    enum class CommandLineAction
    {
        Generate,
        ShowHelp,
        ShowVersion
    };

    /** Result of the @ref CommandLineParser. */
    struct CommandLineOptions
    {
        CommandLineAction _action = CommandLineAction::Generate;
        /** Only used by @ref CommandLineAction::Generate. */
        Core::Workflow::GenerationSettings _settings;
        /** */
        CommandLineOptions() = default;
    };

}
