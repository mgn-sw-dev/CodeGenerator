
#include <CodeGenerator/Core/Common/FileSystem.h>
#include <VmmParser/Ldf/LdfParser.h>
#include <CodeGenerator/Core/Database/LinDatabase.h>
#include <sstream>

using namespace CodeGenerator::Core::Common;
using namespace VmmParser::Ldf;
using namespace std;
using namespace std::filesystem;

namespace CodeGenerator::Core::Database
{
	LinDatabase::LinDatabase()
		: _ldfDatabase()
		, _name()
	{
	}

	void LinDatabase::clear()
	{
		this->_ldfDatabase = LdfDatabase();
		this->_name.clear();
	}

	void LinDatabase::loadLdfDatabase(const path & ldfPath, const LdfModes & ldfModes)
	{
		if (!FileSystem::existsCaseSensitive(ldfPath))
		{
			throw runtime_error("LinDatabase::loadLdfDatabase: Ldf file '" + ldfPath.string() + "' does not exist.");
		}
		istringstream file(FileSystem::readTextAsUtf8(ldfPath));
		LdfParser parser(&file);
		parser.setLdfModes(ldfModes);
		parser.parse(this->_ldfDatabase);
	}

}
