
#include <OptiScan/Core/Common/FileSystem.h>
#include <OptiScan/Parser/Ldf/LdfParser.h>
#include <OptiScan/Core/Database/LinDatabase.h>
#include <sstream>

using namespace OptiScan::Core::Common;
using namespace OptiScan::Parser::Ldf;
using namespace std;
using namespace std::filesystem;

namespace OptiScan::Core::Database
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
