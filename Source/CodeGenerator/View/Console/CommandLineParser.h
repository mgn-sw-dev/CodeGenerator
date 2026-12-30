#pragma once

#include <CodeGenerator/View/Console/CommandLineOptions.h>
#include <cstddef>
#include <string>
#include <vector>

namespace CodeGenerator::View::Console
{
    /** Reads the arguments of the program. */
    class CommandLineParser
    {
    public:
        /** @param arguments without the name of the program. */
        explicit CommandLineParser(const std::vector<std::string> & arguments);
        /** Description of the call and all options. */
        static std::string helpText();
        /** @throw invalid_argument if the arguments are not valid. */
        CommandLineOptions parse();
    private:
        static inline const std::string OptionAcceptDbcDeviations = "--accept-dbc-deviations";
        static inline const std::string OptionCheck = "--check";
        static inline const std::string OptionHelp = "--help";
        static inline const std::string OptionHelpShort = "-h";
        static inline const std::string OptionIgnoreSignalErrors = "--ignore-signal-errors";
        static inline const std::string OptionOutput = "--output";
        static inline const std::string OptionOutputDefault = "--output-default";
        static inline const std::string OptionOutputShort = "-o";
        static inline const std::string OptionPrefix = "-";
        static inline const std::string OptionSkipMetaDataCheck = "--skip-meta-data-check";
        static inline const std::string OptionVersion = "--version";
        static inline const std::string OptionVersionShort = "-v";

        std::vector<std::string> _arguments;
        CommandLineOptions _options;
        /** Index of the next argument. */
        size_t _position;

        /** Option and description in two columns, the option may be empty. */
        static std::string helpLine(const std::string & option, const std::string & description);
        /** */
        static bool isOption(const std::string & argument);
        /** Reads the argument at @ref _position and its values. */
        void parseArgument();
        /** @param option the value belongs to.
         *  @throw invalid_argument if there is no value. */
        std::string readValue(const std::string & option);
        /** @throw invalid_argument if there is more than one config. */
        void setConfigPath(const std::string & configPath);
        /** @throw invalid_argument if the output is set more than once. */
        void setOutputMode(Core::Workflow::OutputMode outputMode);
    };

}
