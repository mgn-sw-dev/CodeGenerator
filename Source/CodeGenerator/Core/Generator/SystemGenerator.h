#pragma once

#include <CodeGenerator/Core/Common/DateTime.h>
#include <CodeGenerator/Core/System/GeneratorSystem.h>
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

        SystemGenerator() = default;
        /** Recreates @ref _files.
         *  @param time generation time written to the files.
         *  @throw runtime_error if a file cannot be generated. */
        void generate(const System::GeneratorSystem & system, const Common::DateTime & time);
        /** Log<name>Gen<generation>-<version>-<yyyy-MM-dd>.txt */
        static std::string logFileName(const System::GeneratorSystem & system, const Common::Date & date);
    private:
        static inline const std::string LogFileExtension = ".txt";
        static inline const std::string LogFileNamePrefix = "Log";

        /** */
        void addFile(GeneratedFileType type, const std::string & name, const std::string & content);
    };

}
