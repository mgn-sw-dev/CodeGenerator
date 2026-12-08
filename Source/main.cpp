#include <OptiScan/Core/Database/SystemDatabase.h>
#include <OptiScan/View/Console/ConsoleLogHandler.h>
#include <exception>
#include <string>

using namespace OptiScan::Core::Database;
using namespace OptiScan::View::Console;

namespace
{
	// Hard coded while there is no command line yet, so the program runs straight from
	// the IDE. To be replaced in P8.
	const std::string ConfigPath = "C:/CodeGenerator/Test/IceBiodiesel/ConfigIceBiodieselGen2.json";
}

int main()
{
	ConsoleLogHandler logHandler;
	SystemDatabase systemDatabase;
	systemDatabase.setLogHandler(&logHandler);
	int result = 0;
	try
	{
		systemDatabase.loadFromConfigFile(ConfigPath);
		systemDatabase.loadSelectionTables();
		systemDatabase.loadVmms();
		systemDatabase.checkSignalsInVmms();
		systemDatabase.loadMapping();
	}
	catch (const std::exception & error)
	{
		logHandler.logError(std::string("CodeGenerator: ") + error.what());
		result = 1;
	}
	return result;
}
