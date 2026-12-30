#pragma once

#include <CodeGenerator/Core/Log/LogHandler.h>

namespace CodeGenerator::View::Console
{
    class ConsoleLogHandler : public Core::Log::LogHandler
    {
    public:
        void log(const std::string & message) override;
        void logError(const std::string & message) override;
        void logInfo(const std::string & message) override;
        void logWarning(const std::string & message) override;
    };

}
