#include <CodeGenerator/Core/Workflow/GeneratedFileWriter.h>
#include <CodeGenerator/Core/Workflow/GenerationWorkflow.h>
#include <CodeGeneratorTest/Common/TestProject.h>
#include <Extern/Nlohmann/json.hpp>
#include <gtest/gtest.h>
#include <exception>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

using namespace CodeGenerator::Core::Workflow;
using namespace CodeGeneratorTest::Common;
using namespace std;

namespace CodeGeneratorTest::Core::Workflow
{
	/** Files in @p folder whose name starts with @p prefix and ends with @p extension. */
	static vector<filesystem::path> findFiles(const filesystem::path & folder, const string & prefix, const string & extension)
	{
		vector<filesystem::path> result;
		if (filesystem::is_directory(folder))
		{
			for (const filesystem::directory_entry & entry : filesystem::directory_iterator(folder))
			{
				const filesystem::path & filePath = entry.path();
				if (filePath.filename().string().rfind(prefix, 0) == 0 && filePath.extension() == extension)
				{
					result.push_back(filePath);
				}
			}
		}
		return result;
	}

	/** Runs the workflow and returns the message of its error, empty if there is none. So the
	 *  tests notice if it fails for another reason than expected. */
	static string runWithError(const GenerationSettings & settings)
	{
		string result;
		try
		{
			GenerationWorkflow().run(settings);
		}
		catch (const exception & error)
		{
			result = error.what();
		}
		return result;
	}

	TEST(GenerationWorkflowTest, writesAllFilesNextToConfig)
	{
		const TestProject project;
		GenerationWorkflow().run(project.createSettings());

		const filesystem::path folder = project.folder() / "Config" / "Generated";
		const vector<filesystem::path> headers = findFiles(folder, "ArtificialSystem", ".h");
		const vector<filesystem::path> specifications = findFiles(folder, "SystemSpecification", ".json");
		ASSERT_EQ(headers.size(), 1u);
		ASSERT_EQ(specifications.size(), 1u);
		EXPECT_EQ(findFiles(folder, "Log", ".txt").size(), 1u);

		const string header = TestProject::readFile(headers[0]);
		const string specification = TestProject::readFile(specifications[0]);
		EXPECT_TRUE(nlohmann::json::accept(specification));
		for (const string & signalName : { "Speed", "Temperature" })
		{
			EXPECT_NE(header.find(signalName), string::npos) << signalName;
			EXPECT_NE(specification.find(signalName), string::npos) << signalName;
		}
	}

	TEST(GenerationWorkflowTest, writesNoFilesForCheck)
	{
		const TestProject project;
		GenerationSettings settings = project.createSettings();
		settings._writeFiles = false;
		GenerationWorkflow().run(settings);
		EXPECT_FALSE(filesystem::exists(project.folder() / "Config" / "Generated"));
	}

	TEST(GenerationWorkflowTest, writesFirmwareAndSpecificationSeparately)
	{
		const TestProject project;
		const shared_ptr<const GenerationResult> result = make_shared<GenerationResult>(
			GenerationWorkflow().generate(project.createSettings()));
		EXPECT_FALSE(filesystem::exists(project.folder() / "Config" / "Generated"));

		const filesystem::path firmware = project.folder() / "Firmware";
		const filesystem::path specification = project.folder() / "Specification";
		GeneratedFileWriter writer(result, nullptr);
		writer.writeFirmware(firmware);
		EXPECT_EQ(findFiles(firmware, "ArtificialSystem", ".h").size(), 1u);
		EXPECT_FALSE(filesystem::exists(specification));

		writer.writeSpecification(specification);
		EXPECT_EQ(findFiles(specification, "SystemSpecification", ".json").size(), 1u);
		EXPECT_TRUE(findFiles(specification, "", ".h").empty());
		EXPECT_TRUE(findFiles(firmware, "", ".json").empty());
		const vector<filesystem::path> logs = findFiles(specification, "Log", ".txt");
		ASSERT_EQ(logs.size(), 1u);
		// The log also names the files that were written before.
		const string log = TestProject::readFile(logs[0]);
		EXPECT_NE(log.find("ArtificialSystem"), string::npos);
		EXPECT_NE(log.find("SystemSpecification"), string::npos);
	}

	TEST(GenerationWorkflowTest, stopsOnMissingSignal)
	{
		const TestProject project;
		project.selectMissingSignal();
		EXPECT_NE(runWithError(project.createSettings()).find("1 signal(s) not found"), string::npos);
		EXPECT_FALSE(filesystem::exists(project.folder() / "Config" / "Generated"));
	}

	TEST(GenerationWorkflowTest, dropsMissingSignalIfErrorsAreIgnored)
	{
		const TestProject project;
		project.selectMissingSignal();
		GenerationSettings settings = project.createSettings();
		settings._ignoreSignalErrors = true;
		GenerationWorkflow().run(settings);

		const vector<filesystem::path> headers = findFiles(project.folder() / "Config" / "Generated", "ArtificialSystem", ".h");
		ASSERT_EQ(headers.size(), 1u);
		const string header = TestProject::readFile(headers[0]);
		EXPECT_NE(header.find("Speed"), string::npos);
		EXPECT_EQ(header.find("NotInDbc"), string::npos);
	}

	TEST(GenerationWorkflowTest, writesIntoFirmwareProject)
	{
		const TestProject project;
		const filesystem::path firmware = project.folder() / "FirmwareTest" / "OptiScan" / "Generated";
		filesystem::create_directories(firmware);
		GenerationSettings settings = project.createSettings();
		settings._outputMode = OutputMode::Project;
		GenerationWorkflow().run(settings);

		EXPECT_EQ(findFiles(firmware, "ArtificialSystem", ".h").size(), 1u);
		EXPECT_EQ(findFiles(project.folder() / "Config", "SystemSpecification", ".json").size(), 1u);
	}

	TEST(GenerationWorkflowTest, needsExactlyOneFirmwareProject)
	{
		const TestProject project;
		GenerationSettings settings = project.createSettings();
		settings._outputMode = OutputMode::Project;
		EXPECT_NE(runWithError(settings).find("found: 0"), string::npos);
		filesystem::create_directories(project.folder() / "FirmwareA" / "OptiScan" / "Generated");
		filesystem::create_directories(project.folder() / "FirmwareB" / "OptiScan" / "Generated");
		EXPECT_NE(runWithError(settings).find("found: 2"), string::npos);
	}

	TEST(GenerationWorkflowTest, rejectsConfigThatDoesNotFitSchema)
	{
		const TestProject project;
		TestProject::writeFile(project.configPath(), "{ \"$schema\": \"../ConfigSchema.json\" }");
		EXPECT_NE(runWithError(project.createSettings()).find("ProjectInfos"), string::npos);
	}

}
