#include <VmmParser/Common/VersionInfo.h>

using namespace std;

namespace VmmParser::Common
{

	string VersionInfo::version()
	{
		// Defined by CMake for this file only, so a new version does not rebuild the others.
		return VMM_PARSER_VERSION;
	}

}
