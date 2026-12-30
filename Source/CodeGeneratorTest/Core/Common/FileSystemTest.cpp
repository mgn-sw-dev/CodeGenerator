#include <CodeGenerator/Core/Common/FileSystem.h>
#include <CodeGeneratorTest/Common/TestProject.h>
#include <gtest/gtest.h>
#include <filesystem>
#include <stdexcept>
#include <string>

using namespace CodeGenerator::Core::Common;
using namespace CodeGeneratorTest::Common;
using namespace std;

namespace CodeGeneratorTest::Core::Common
{
	static const string DegreeLatin1 = "\xB0" "C";
	static const string DegreeUtf8 = "\xC2\xB0" "C";

	TEST(FileSystemTest, convertsLatin1ToUtf8)
	{
		const TestProject project;
		const filesystem::path filePath = project.folder() / "Latin1.txt";
		TestProject::writeFile(filePath, DegreeLatin1);
		EXPECT_EQ(FileSystem::readTextAsUtf8(filePath), DegreeUtf8);
	}

	TEST(FileSystemTest, keepsUtf8)
	{
		const TestProject project;
		const filesystem::path filePath = project.folder() / "Utf8.txt";
		TestProject::writeFile(filePath, DegreeUtf8);
		EXPECT_EQ(FileSystem::readTextAsUtf8(filePath), DegreeUtf8);
	}

	TEST(FileSystemTest, comparesFileNamesCaseSensitive)
	{
		const TestProject project;
		EXPECT_TRUE(FileSystem::existsCaseSensitive(project.folder() / "Config" / "Engine.dbc"));
		EXPECT_FALSE(FileSystem::existsCaseSensitive(project.folder() / "Config" / "engine.dbc"));
	}

	TEST(FileSystemTest, throwsIfFileDoesNotExist)
	{
		const TestProject project;
		EXPECT_THROW(FileSystem::readTextAsUtf8(project.folder() / "Missing.txt"), runtime_error);
	}

}
