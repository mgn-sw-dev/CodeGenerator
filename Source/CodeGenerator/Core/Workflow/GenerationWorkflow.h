#pragma once

#include <CodeGenerator/Core/Log/LogHandler.h>
#include <CodeGenerator/Core/Workflow/GenerationSettings.h>

namespace CodeGenerator::Core::Workflow
{

    /** The complete way from the config to the generated files, independent of the user
     *  interface. */
    class GenerationWorkflow
    {
    public:
        GenerationWorkflow();
        /** Loads and checks the config with its signal lists and vmms, builds the system and
         *  writes the generated files and the log file, if set. No file is written before
         *  everything is generated.
         *  @throw exception if a step fails, the error is not logged. */
        void run(const GenerationSettings & settings) const;
        /** @param logHandler receives all messages, may be nullptr. */
        void setLogHandler(Log::LogHandler * logHandler);
    private:
        Log::LogHandler * _logHandler;
    };

}
