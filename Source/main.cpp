#include <OptiScan/Core/Database/SystemDatabase.h>
#include <OptiScan/Core/System/SystemBuilder.h>
#include <OptiScan/View/Console/ConsoleLogHandler.h>
#include <exception>
#include <string>

using namespace OptiScan::Core::Database;
using namespace OptiScan::Core::System;
using namespace OptiScan::View::Console;

namespace
{
	// Hard coded while there is no command line yet, so the program runs straight from
	// the IDE. To be replaced in P8.
	const std::string ConfigPath = "C:/CodeGenerator/Test/BevLongHaul/ConfigBevLongHaul.json";
	// Selected can signals that another dbc of the bus defines differently are taken as
	// defined in the signal list and logged as warning instead of being signal errors.
	const bool AcceptDbcDeviations = false;
	// Implausible signal meta data (ranges, SNA/ERR/RES) is logged as warning.
	const bool CheckSignalMetaData = true;
	// Signals with signal errors (not found in their vmm, overlapping, defined differently in
	// another dbc of the bus) are logged and dropped instead of stopping the generator.
	const bool IgnoreSignalErrors = true;
}

int main()
{
	ConsoleLogHandler logHandler;
	SystemDatabase systemDatabase;
	systemDatabase.setAcceptDbcDeviations(AcceptDbcDeviations);
	systemDatabase.setCheckSignalMetaData(CheckSignalMetaData);
	systemDatabase.setIgnoreSignalErrors(IgnoreSignalErrors);
	systemDatabase.setLogHandler(&logHandler);
	SystemBuilder systemBuilder;
	systemBuilder.setLogHandler(&logHandler);
	int result = 0;
	try
	{
		systemDatabase.loadFromConfigFile(ConfigPath);
		systemDatabase.loadSelectionTables();
		systemDatabase.loadVmms();
		systemDatabase.checkSignalsInVmms();
		systemDatabase.checkSignalMetaData();
		systemDatabase.loadMapping();
		systemBuilder.build(systemDatabase);
	}
	catch (const std::exception & error)
	{
		logHandler.logError(std::string("CodeGenerator: ") + error.what());
		result = 1;
	}
	return result;
}
