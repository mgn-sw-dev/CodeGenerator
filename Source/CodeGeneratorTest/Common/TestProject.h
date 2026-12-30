#pragma once

#include <CodeGenerator/Core/Workflow/GenerationSettings.h>
#include <filesystem>
#include <string>

namespace CodeGeneratorTest::Common
{
    /** Small artificial project in a temporary folder: one can bus with the dbc Engine and the
     *  selected signals Speed and Temperature. The folder is deleted with the object. */
    class TestProject
    {
    public:
        TestProject();
        TestProject(const TestProject & other) = delete;
        ~TestProject();
        /** */
        TestProject & operator = (const TestProject & other) = delete;
        /** Path of the config, in the folder Config of the project. */
        std::filesystem::path configPath() const;
        /** Settings to generate this project without options. */
        CodeGenerator::Core::Workflow::GenerationSettings createSettings() const;
        /** Folder of the project. */
        const std::filesystem::path & folder() const;
        /** @throw runtime_error if the file cannot be read. */
        static std::string readFile(const std::filesystem::path & filePath);
        /** Lets the signal list contain a signal that is not in the dbc. */
        void selectMissingSignal() const;
        /** Creates the folders of @p filePath too.
         *  @throw runtime_error if the file cannot be written. */
        static void writeFile(const std::filesystem::path & filePath, const std::string & text);
    private:
        std::filesystem::path _folder;

        /** Entry of the signal list, the message is always EngineData. */
        static std::string signalToJson(const std::string & signalName);
        /** */
        void writeSignalList(const std::string & secondSignalName) const;
    };

}
