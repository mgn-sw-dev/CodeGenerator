#include <CodeGenerator/View/Console/ConsoleApplication.h>
#include <CodeGeneratorTest/Common/TestProject.h>
#include <gtest/gtest.h>
#include <string>
#include <vector>

using namespace CodeGenerator::View::Console;
using namespace CodeGeneratorTest::Common;
using namespace std;

namespace CodeGeneratorTest::View::Console
{
	/** The exit codes are used by scripts, so the tests compare the numbers themselves. */
	static int run(const vector<string> & arguments)
	{
		ConsoleApplication application;
		return application.run(arguments);
	}

	TEST(ConsoleApplicationTest, returns0AfterGeneration)
	{
		const TestProject project;
		EXPECT_EQ(run({ project.configPath().string() }), 0);
	}

	TEST(ConsoleApplicationTest, returns1WithoutGeneration)
	{
		EXPECT_EQ(run({}), 1);
		EXPECT_EQ(run({ "--help" }), 1);
		EXPECT_EQ(run({ "--version" }), 1);
	}

	TEST(ConsoleApplicationTest, returns2OnGenerationError)
	{
		const TestProject project;
		EXPECT_EQ(run({ (project.folder() / "Missing.json").string() }), 2);
	}

	TEST(ConsoleApplicationTest, returns3OnInvalidCall)
	{
		EXPECT_EQ(run({ "--unknown" }), 3);
	}

}
