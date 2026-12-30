#include <CodeGenerator/View/Console/CommandLineParser.h>
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
#include <vector>

using namespace CodeGenerator::Core::Workflow;
using namespace CodeGenerator::View::Console;
using namespace std;

namespace CodeGeneratorTest::View::Console
{
	/** */
	static CommandLineOptions parse(const vector<string> & arguments)
	{
		return CommandLineParser(arguments).parse();
	}

	TEST(CommandLineParserTest, usesDefaultsWithoutOptions)
	{
		const CommandLineOptions options = parse({ "Config.json" });
		EXPECT_EQ(options._action, CommandLineAction::Generate);
		EXPECT_EQ(options._settings._configPath, "Config.json");
		EXPECT_EQ(options._settings._outputMode, OutputMode::Generated);
		EXPECT_FALSE(options._settings._acceptDbcDeviations);
		EXPECT_FALSE(options._settings._ignoreSignalErrors);
		EXPECT_TRUE(options._settings._checkSignalMetaData);
		EXPECT_TRUE(options._settings._writeFiles);
	}

	TEST(CommandLineParserTest, readsSwitches)
	{
		const CommandLineOptions options = parse({ "--check", "--accept-dbc-deviations", "Config.json",
			"--ignore-signal-errors", "--skip-meta-data-check", "--output-default" });
		EXPECT_EQ(options._settings._configPath, "Config.json");
		EXPECT_EQ(options._settings._outputMode, OutputMode::Project);
		EXPECT_TRUE(options._settings._acceptDbcDeviations);
		EXPECT_TRUE(options._settings._ignoreSignalErrors);
		EXPECT_FALSE(options._settings._checkSignalMetaData);
		EXPECT_FALSE(options._settings._writeFiles);
	}

	TEST(CommandLineParserTest, readsOutputFolders)
	{
		const CommandLineOptions options = parse({ "Config.json", "--output", "Firmware", "Specification" });
		EXPECT_EQ(options._settings._outputMode, OutputMode::Custom);
		EXPECT_EQ(options._settings._customFirmwarePath, "Firmware");
		EXPECT_EQ(options._settings._customSpecificationPath, "Specification");
	}

	TEST(CommandLineParserTest, showsHelpAndVersion)
	{
		EXPECT_EQ(parse({})._action, CommandLineAction::ShowHelp);
		EXPECT_EQ(parse({ "--help" })._action, CommandLineAction::ShowHelp);
		EXPECT_EQ(parse({ "-v" })._action, CommandLineAction::ShowVersion);
	}

	TEST(CommandLineParserTest, rejectsInvalidArguments)
	{
		EXPECT_THROW(parse({ "Config.json", "--unknown" }), invalid_argument);
		EXPECT_THROW(parse({ "Config.json", "Second.json" }), invalid_argument);
		EXPECT_THROW(parse({ "Config.json", "--output", "Firmware" }), invalid_argument);
		EXPECT_THROW(parse({ "Config.json", "--output-default", "-o", "Firmware", "Specification" }), invalid_argument);
	}

}
