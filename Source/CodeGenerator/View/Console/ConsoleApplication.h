#pragma once

#include <CodeGenerator/Core/Workflow/GenerationSettings.h>
#include <CodeGenerator/View/Console/ConsoleLogHandler.h>
#include <string>
#include <vector>

namespace CodeGenerator::View::Console
{
    /** The code generator as command line program. */
    class ConsoleApplication
    {
    public:
        ConsoleApplication() = default;
        /** @param arguments without the name of the program.
         *  @return exit code of the program. */
        int run(const std::vector<std::string> & arguments);
    private:
        static constexpr int ExitCodeSuccess = 0;
        static constexpr int ExitCodeNoGeneration = 1;
        static constexpr int ExitCodeGenerationError = 2;
        static constexpr int ExitCodeInvalidCall = 3;

        ConsoleLogHandler _logHandler;

        /** @return exit code of the program. */
        int generate(const Core::Workflow::GenerationSettings & settings);
    };

}
