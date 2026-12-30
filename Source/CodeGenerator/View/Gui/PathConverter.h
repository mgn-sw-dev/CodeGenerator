#pragma once

#include <QString>
#include <filesystem>

namespace CodeGenerator::View::Gui
{

    /** Converts paths between Qt and the core, umlauts included. */
    class PathConverter
    {
    public:
        PathConverter() = delete;
        /** */
        static std::filesystem::path toPath(const QString & path);
        /** With the separators of the operating system. */
        static QString toString(const std::filesystem::path & path);
    };

}
