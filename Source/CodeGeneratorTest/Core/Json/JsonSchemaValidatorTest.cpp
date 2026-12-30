#include <CodeGenerator/Core/Json/JsonSchemaValidator.h>
#include <CodeGeneratorTest/Common/TestProject.h>
#include <Extern/Nlohmann/json.hpp>
#include <gtest/gtest.h>
#include <exception>
#include <filesystem>
#include <string>

using namespace CodeGenerator::Core::Json;
using namespace CodeGeneratorTest::Common;
using namespace nlohmann;
using namespace std;

namespace CodeGeneratorTest::Core::Json
{
	static const string SchemaText = "{ \"type\": \"object\", \"properties\": { \"Count\": { \"type\": \"integer\" } } }";

	/** Loads the schema named in @p document and validates it.
	 *  @return message of the error, empty if there is none. */
	static string validate(const json & document, const filesystem::path & baseFolder)
	{
		string result;
		try
		{
			JsonSchemaValidator validator(document);
			validator.loadSchemaFromJson(baseFolder);
			validator.validate();
		}
		catch (const exception & error)
		{
			result = error.what();
		}
		return result;
	}

	TEST(JsonSchemaValidatorTest, loadsSchemaRelativeToFolder)
	{
		const TestProject project;
		TestProject::writeFile(project.folder() / "Schema.json", SchemaText);
		EXPECT_EQ(validate({ { "$schema", "Schema.json" }, { "Count", 1 } }, project.folder()), "");
		EXPECT_NE(validate({ { "$schema", "Schema.json" }, { "Count", "one" } }, project.folder()).find("Count"), string::npos);
	}

	TEST(JsonSchemaValidatorTest, rejectsFileThatIsNoSchema)
	{
		const TestProject project;
		TestProject::writeFile(project.folder() / "Schema.json", "<html></html>");
		EXPECT_NE(validate({ { "$schema", "Schema.json" } }, project.folder()).find("Failed to parse schema"), string::npos);
	}

	TEST(JsonSchemaValidatorTest, namesUrlThatCannotBeLoaded)
	{
		// No server listens on this port, so the test needs no internet.
		const string url = "http://127.0.0.1:1/Schema.json";
		EXPECT_NE(validate({ { "$schema", url } }, filesystem::path()).find(url), string::npos);
	}

}
