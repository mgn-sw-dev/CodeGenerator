
#include <CodeGenerator/Core/Common/FileSystem.h>
#include <CodeGenerator/Core/Json/JsonFile.h>
#include <fstream>

using namespace CodeGenerator::Core::Common;
using namespace nlohmann;
using namespace std;
using namespace std::filesystem;

namespace CodeGenerator::Core::Json
{
void JsonFile::buildJsonPathWithExtension(const path & systemPath, const string & jsonFileName, path & jsonPath)
{
	jsonPath.clear();
	jsonPath = systemPath;
	jsonPath.append(jsonFileName);
	if (!jsonPath.has_extension())
	{
		jsonPath += ".json";
	}
}

void JsonFile::loadJsonFile(const path & jsonPath, json & jsonRootObject)
	{
		if (!FileSystem::existsCaseSensitive(jsonPath))
		{
			throw runtime_error("JsonFile::loadJsonFile: Json file '" + jsonPath.string() + "' does not exist.");
		}
		ifstream file(jsonPath);
		if (!file.is_open())
		{
			throw runtime_error("JsonFile::loadJsonFile: Could not open json file '" + jsonPath.string() + "'.");
		}
		try
		{
			file >> jsonRootObject;
		}
		catch (const json::parse_error & error)
		{
			throw runtime_error("JsonFile::loadJsonFile: JSON Parse Error: " + string(error.what()));
		}
	}
}
