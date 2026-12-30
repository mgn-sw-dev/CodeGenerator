#pragma once

#include <CodeGenerator/Core/Log/LogHandler.h>
#include <CodeGenerator/Core/Log/LogRecorder.h>
#include <CodeGenerator/Core/Workflow/GenerationResult.h>
#include <CodeGenerator/Core/Workflow/OutputFolders.h>
#include <filesystem>
#include <memory>

namespace CodeGenerator::Core::Workflow
{

    /** Writes the files of a @ref GenerationResult, all at once or separated by their type.
     *  Folders are created if needed, existing files are overwritten. The files start with a byte
     *  order mark, like in the old generator. */
    class GeneratedFileWriter
    {
    public:
        /** @param logHandler receives the names of the written files, may be nullptr. */
        GeneratedFileWriter(std::shared_ptr<const GenerationResult> result, Log::LogHandler * logHandler);
        /** Writes all files and the log.
         *  @throw runtime_error if a file cannot be written. */
        void writeAll(const OutputFolders & folders);
        /** Writes only the source files of the firmware.
         *  @throw runtime_error if a file cannot be written. */
        void writeFirmware(const std::filesystem::path & folder);
        /** Writes only the specification and the log.
         *  @throw runtime_error if a file cannot be written. */
        void writeSpecification(const std::filesystem::path & folder);
    private:
        /** Files written so far, they belong to the log file too. */
        Log::LogRecorder _logRecorder;
        std::shared_ptr<const GenerationResult> _result;

        /** @throw runtime_error if the file cannot be written. */
        void writeFile(const Generator::GeneratedFile & file, const std::filesystem::path & folder);
        /** @throw runtime_error if a file cannot be written. */
        void writeFiles(Generator::GeneratedFileType type, const std::filesystem::path & folder);
        /** To be called last, so the log is complete.
         *  @throw runtime_error if the file cannot be written. */
        void writeLog(const std::filesystem::path & folder);
    };

}
