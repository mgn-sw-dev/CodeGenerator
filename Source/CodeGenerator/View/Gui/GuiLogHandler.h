#pragma once

#include <CodeGenerator/Core/Log/LogHandler.h>
#include <CodeGenerator/View/Gui/LogLevel.h>
#include <QObject>
#include <QString>

namespace CodeGenerator::View::Gui
{

    /** Passes the messages of the core on as signal, so they can come from another thread. */
    class GuiLogHandler : public QObject, public Core::Log::LogHandler
    {
        Q_OBJECT
    public:
        explicit GuiLogHandler(QObject * parent = nullptr);
        void log(const std::string & message) override;
        void logError(const std::string & message) override;
        void logInfo(const std::string & message) override;
        void logWarning(const std::string & message) override;
    signals:
        /** @param message with the prefix of its level, as in the log file. */
        void messageLogged(CodeGenerator::View::Gui::LogLevel level, const QString & message);
    };

}
