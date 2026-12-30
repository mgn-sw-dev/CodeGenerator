#include <CodeGenerator/View/Console/CommandLineParser.h>
#include <stdexcept>

using namespace CodeGenerator::Core::Workflow;
using namespace std;

namespace CodeGenerator::View::Console
{
	CommandLineParser::CommandLineParser(const vector<string> & arguments)
		: _arguments(arguments)
		, _options()
		, _position(0)
	{
	}

	string CommandLineParser::helpLine(const string & option, const string & description)
	{
		const size_t descriptionColumn = 38;
		string result = "  " + option;
		if (result.size() < descriptionColumn)
		{
			result.resize(descriptionColumn, ' ');
		}
		return result + description + "\n";
	}

	string CommandLineParser::helpText()
	{
		return "Generates the files for the firmware and the system specification from a config.\n"
			"\n"
			"Usage: CodeGenerator <config.json> [options]\n"
			"\n"
			"Output, without option all files are written to the folder Generated next to the config:\n"
			+ CommandLineParser::helpLine(CommandLineParser::OptionOutputDefault, "Source files to ../Firmware*/OptiScan/Generated,")
			+ CommandLineParser::helpLine("", "specification and log next to the config")
			+ CommandLineParser::helpLine(CommandLineParser::OptionOutputShort + ", " + CommandLineParser::OptionOutput + " <firmware> <spec>",
				"Source files to the first folder,")
			+ CommandLineParser::helpLine("", "specification and log to the second one")
			+ CommandLineParser::helpLine(CommandLineParser::OptionCheck, "Check everything, but write no files")
			+ "\n"
			"Signals, without option every signal error stops the generator:\n"
			+ CommandLineParser::helpLine(CommandLineParser::OptionAcceptDbcDeviations, "Keep can signals that another dbc of the bus")
			+ CommandLineParser::helpLine("", "defines differently, only log a warning")
			+ CommandLineParser::helpLine(CommandLineParser::OptionIgnoreSignalErrors, "Drop signals with errors, only log a warning")
			+ CommandLineParser::helpLine(CommandLineParser::OptionSkipMetaDataCheck, "Do not check ranges and lookup values (SNA, ERR, ...)")
			+ "\n"
			"Information:\n"
			+ CommandLineParser::helpLine(CommandLineParser::OptionHelpShort + ", " + CommandLineParser::OptionHelp, "Show this help")
			+ CommandLineParser::helpLine(CommandLineParser::OptionVersionShort + ", " + CommandLineParser::OptionVersion, "Show the versions")
			+ "\n"
			"Exit code: 0 = success, 1 = nothing generated (help or version),\n"
			"           2 = error while generating, 3 = invalid call\n";
	}

	bool CommandLineParser::isOption(const string & argument)
	{
		return argument.rfind(CommandLineParser::OptionPrefix, 0) == 0;
	}

	CommandLineOptions CommandLineParser::parse()
	{
		this->_options = CommandLineOptions();
		this->_position = 0;
		while (this->_position < this->_arguments.size())
		{
			this->parseArgument();
		}
		if (this->_options._action == CommandLineAction::Generate && this->_options._settings._configPath.empty())
		{
			this->_options._action = CommandLineAction::ShowHelp;
		}
		return this->_options;
	}

	void CommandLineParser::parseArgument()
	{
		const string argument = this->_arguments.at(this->_position);
		this->_position++;
		if (argument == CommandLineParser::OptionAcceptDbcDeviations)
		{
			this->_options._settings._acceptDbcDeviations = true;
		}
		else if (argument == CommandLineParser::OptionCheck)
		{
			this->_options._settings._writeFiles = false;
		}
		else if (argument == CommandLineParser::OptionHelp || argument == CommandLineParser::OptionHelpShort)
		{
			this->_options._action = CommandLineAction::ShowHelp;
		}
		else if (argument == CommandLineParser::OptionIgnoreSignalErrors)
		{
			this->_options._settings._ignoreSignalErrors = true;
		}
		else if (argument == CommandLineParser::OptionOutput || argument == CommandLineParser::OptionOutputShort)
		{
			this->setOutputMode(OutputMode::Custom);
			this->_options._settings._customFirmwarePath = this->readValue(argument);
			this->_options._settings._customSpecificationPath = this->readValue(argument);
		}
		else if (argument == CommandLineParser::OptionOutputDefault)
		{
			this->setOutputMode(OutputMode::Project);
		}
		else if (argument == CommandLineParser::OptionSkipMetaDataCheck)
		{
			this->_options._settings._checkSignalMetaData = false;
		}
		else if (argument == CommandLineParser::OptionVersion || argument == CommandLineParser::OptionVersionShort)
		{
			this->_options._action = CommandLineAction::ShowVersion;
		}
		else if (CommandLineParser::isOption(argument))
		{
			throw invalid_argument("Unknown option '" + argument + "'");
		}
		else
		{
			this->setConfigPath(argument);
		}
	}

	string CommandLineParser::readValue(const string & option)
	{
		string result;
		if (this->_position < this->_arguments.size() && !CommandLineParser::isOption(this->_arguments.at(this->_position)))
		{
			result = this->_arguments.at(this->_position);
			this->_position++;
		}
		if (result.empty())
		{
			throw invalid_argument("Option '" + option + "' needs a folder for the firmware and one for the specification");
		}
		return result;
	}

	void CommandLineParser::setConfigPath(const string & configPath)
	{
		if (!this->_options._settings._configPath.empty())
		{
			throw invalid_argument("More than one config is given: '" + this->_options._settings._configPath.string()
				+ "' and '" + configPath + "'");
		}
		this->_options._settings._configPath = configPath;
	}

	void CommandLineParser::setOutputMode(OutputMode outputMode)
	{
		if (this->_options._settings._outputMode != OutputMode::Generated)
		{
			throw invalid_argument("Only one of the options '" + CommandLineParser::OptionOutput + "' and '"
				+ CommandLineParser::OptionOutputDefault + "' can be given, and only once");
		}
		this->_options._settings._outputMode = outputMode;
	}

}
