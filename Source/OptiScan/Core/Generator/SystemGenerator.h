#pragma once

#include <OptiScan/Core/Common/DateTime.h>
#include <OptiScan/Core/LogHandler.h>
#include <OptiScan/Core/System/GeneratorSystem.h>
#include <filesystem>
#include <string>
#include <vector>

namespace OptiScan::Core::Generator
{

    /** File created by a generator. */
    struct GeneratedFile
    {
        /** Utf-8 without byte order mark, lines end with \n. */
        std::string _content;
        std::string _name;
    };

    /** Generates all files of a system. */
    class SystemGenerator
    {
    public:
        std::vector<GeneratedFile> _files;

        SystemGenerator();
        /** Recreates @ref _files.
         *  @param time generation time written to the files.
         *  @throw runtime_error if a file cannot be generated. */
        void generate(const System::GeneratorSystem & system, const Common::DateTime & time);
        /** */
        void setLogHandler(LogHandler * logHandler);
        /** Writes @ref _files to @p directory, which is created if needed. Existing files are
         *  overwritten. The files start with a byte order mark, like in the old generator.
         *  @throw runtime_error if a file cannot be written. */
        void writeFiles(const std::filesystem::path & directory) const;
    private:
        LogHandler * _logHandler;
    };

}
