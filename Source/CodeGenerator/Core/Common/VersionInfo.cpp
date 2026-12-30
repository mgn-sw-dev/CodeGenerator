#include <CodeGenerator/Core/Common/VersionInfo.h>

using namespace std;

namespace CodeGenerator::Core::Common
{

	string VersionInfo::version()
	{
		// Defined by CMake for this file only, so a new version does not rebuild the others.
		return CODE_GENERATOR_VERSION;
	}

}
