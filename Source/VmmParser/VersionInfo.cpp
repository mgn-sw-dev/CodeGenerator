#include <VmmParser/VersionInfo.h>

using namespace std;

namespace VmmParser
{

	string VersionInfo::version()
	{
		// Defined by CMake for this file only, so a new version does not rebuild the others.
		return VMM_PARSER_VERSION;
	}

}
