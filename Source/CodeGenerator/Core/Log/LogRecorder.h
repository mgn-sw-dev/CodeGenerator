#pragma once

#include <CodeGenerator/Core/Log/LogHandler.h>
#include <string>

namespace CodeGenerator::Core::Log
{

    /** Records all messages for the log file and forwards them to another log handler. */
    class LogRecorder : public LogHandler
    {
    public:
        /** Everything logged so far, one message per line. */
        std::string _text;

        /** @param logHandler receives all messages too, may be nullptr. */
        explicit LogRecorder(LogHandler * logHandler);
        void log(const std::string & message) override;
        void logError(const std::string & message) override;
        void logInfo(const std::string & message) override;
        void logWarning(const std::string & message) override;
    private:
        LogHandler * _logHandler;

        /** */
        void addLine(const std::string & line);
    };

}
