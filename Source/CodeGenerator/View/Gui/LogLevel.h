#pragma once

namespace CodeGenerator::View::Gui
{

    /** Importance of a log message. */
    enum class LogLevel
    {
        /** Text without level, e.g. the tables of the log. */
        Plain,
        Info,
        Warning,
        Error
    };

}
