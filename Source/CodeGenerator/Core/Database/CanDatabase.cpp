
#include <CodeGenerator/Core/Common/FileSystem.h>
#include <CodeGenerator/Core/Database/CanDatabase.h>
#include <VmmParser/Dbc/DbcParser.h>
#include <sstream>

using namespace CodeGenerator::Core::Common;
using namespace VmmParser::Dbc;
using namespace std;
using namespace std::filesystem;

namespace CodeGenerator::Core::Database
{
	CanDatabase::CanDatabase()
		: _dbcDatabase()
		, _name()
	{
	}

	void CanDatabase::clear()
	{
		this->_dbcDatabase = DbcDatabase();
		this->_name.clear();
	}

	void CanDatabase::loadDbcDatabase(const path & dbcPath)
	{
		if (!FileSystem::existsCaseSensitive(dbcPath))
		{
			throw runtime_error("CanDatabase::loadDbcDatabase: Dbc file '" + dbcPath.string() + "' does not exist.");
		}
		istringstream file(FileSystem::readTextAsUtf8(dbcPath));
		DbcParser parser(&file);
		parser.parse(this->_dbcDatabase);
	}

}
