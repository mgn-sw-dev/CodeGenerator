
#include <CodeGenerator/Core/Common/FileSystem.h>
#include <CodeGenerator/Core/Database/XcpDatabase.h>
#include <VmmParser/A2l/A2lParser.h>
#include <VmmParser/A2l/IfData/Xcp/XcpIfDataParser.h>
#include <memory>
#include <sstream>

using namespace CodeGenerator::Core::Common;
using namespace VmmParser::A2l;
using namespace std;
using namespace std::filesystem;

namespace CodeGenerator::Core::Database
{
	XcpDatabase::XcpDatabase()
		: _a2lDatabase()
		, _name()
	{
	}

	void XcpDatabase::clear()
	{
		this->_a2lDatabase = A2lDatabase();
		this->_name.clear();
	}

	void XcpDatabase::loadA2lDatabase(const path & a2lPath)
	{
		if (!FileSystem::existsCaseSensitive(a2lPath))
		{
			throw runtime_error("XcpDatabase::loadA2lDatabase: A2l file '" + a2lPath.string() + "' does not exist.");
		}
		istringstream file(FileSystem::readTextAsUtf8(a2lPath));
		A2lParser parser(&file);
		// Without a registered IF_DATA parser every IF_DATA block is skipped, so the
		// XCP part of the A2L would never reach the model. Both flavours are needed:
		// Config::CanBusType knows Xcp and XcpPlus.
		parser.addIfDataParser(make_shared<IfData::Xcp::XcpIfDataParser>());
		parser.addIfDataParser(make_shared<IfData::Xcp::XcpPlusIfDataParser>());
		parser.parse(this->_a2lDatabase);
	}
}
