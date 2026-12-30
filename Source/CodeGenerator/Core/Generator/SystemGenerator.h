#pragma once

#include <CodeGenerator/Core/Common/DateTime.h>
#include <CodeGenerator/Core/Log/LogHandler.h>
#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <filesystem>
#include <string>
#include <vector>

namespace CodeGenerator::Core::Generator
{

    /** Sets the folder of a @ref GeneratedFile. */
    enum class GeneratedFileType
    {
        /** Source file for the firmware. */
        Firmware,
        /** Describes the system, also used for the log file. */
        Specification
    };

    /** File created by a generator. */
    struct GeneratedFile
    {
        /** Utf-8 without byte order mark, lines end with \n. */
        std::string _content;
        std::string _name;
        GeneratedFileType _type = GeneratedFileType::Firmware;
    };

    /** Generates all files of a system. The specifications of StandardTrace and VoiceToCan are
     *  the same for all projects, so they are maintained by hand and not generated. */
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
        void setLogHandler(Log::LogHandler * logHandler);
        /** Writes @ref _files to the directory of their type, which is created if needed.
         *  Existing files are overwritten. The files start with a byte order mark, like in the
         *  old generator.
         *  @throw runtime_error if a file cannot be written. */
        void writeFiles(const std::filesystem::path & firmwareDirectory, const std::filesystem::path & specificationDirectory) const;
        /** Writes Log<name>Gen<generation>-<version>-<yyyy-MM-dd>.txt to @p directory, in the same
         *  way as @ref writeFiles. To be called last, so the log is complete.
         *  @param log everything logged so far.
         *  @throw runtime_error if the file cannot be written. */
        void writeLogFile(const System::GeneratorSystem & system, const Common::DateTime & time, const std::string & log,
            const std::filesystem::path & directory) const;
    private:
        static inline const std::string LogFileExtension = ".txt";
        static inline const std::string LogFileNamePrefix = "Log";

        Log::LogHandler * _logHandler;

        /** */
        void addFile(GeneratedFileType type, const std::string & name, const std::string & content);
        /** @throw runtime_error if the file cannot be written. */
        void writeFile(const GeneratedFile & file, const std::filesystem::path & directory) const;
    };

}
