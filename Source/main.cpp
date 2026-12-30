#include <OptiScan/Core/Common/DateTime.h>
#include <OptiScan/Core/Database/SystemDatabase.h>
#include <OptiScan/Core/Generator/SystemGenerator.h>
#include <OptiScan/Core/Log/LogRecorder.h>
#include <OptiScan/Core/System/SystemBuilder.h>
#include <OptiScan/Core/System/SystemLogger.h>
#include <OptiScan/View/Console/ConsoleLogHandler.h>
#include <exception>
#include <filesystem>
#include <string>

using namespace OptiScan::Core;
using namespace OptiScan::Core::Log;
using namespace OptiScan::Core::Common;
using namespace OptiScan::Core::Database;
using namespace OptiScan::Core::Generator;
using namespace OptiScan::Core::System;
using namespace OptiScan::View::Console;

namespace
{
	// Hard coded while there is no command line yet, so the program runs straight from
	// the IDE. To be replaced in P8.
	const std::string ConfigPath = "C:/CodeGenerator/Test/ElektroTrucker/ConfigElektroTrucker.json";
	// Selected can signals that another dbc of the bus defines differently are taken as
	// defined in the signal list and logged as warning instead of being signal errors.
	const bool AcceptDbcDeviations = false;
	// Implausible signal meta data (ranges, SNA/ERR/RES) is logged as warning.
	const bool CheckSignalMetaData = true;
	// Signals with signal errors (not found in their vmm, overlapping, defined differently in
	// another dbc of the bus) are logged and dropped instead of stopping the generator.
	const bool IgnoreSignalErrors = true;
	// Folder for the generated files, next to the config.
	const std::string OutputFolder = "Generated";
}

int main()
{
	ConsoleLogHandler consoleLogHandler;
	LogRecorder logHandler(&consoleLogHandler);
	logHandler.log(DateTime::now().toString());
	SystemDatabase systemDatabase;
	systemDatabase.setAcceptDbcDeviations(AcceptDbcDeviations);
	systemDatabase.setCheckSignalMetaData(CheckSignalMetaData);
	systemDatabase.setIgnoreSignalErrors(IgnoreSignalErrors);
	systemDatabase.setLogHandler(&logHandler);
	SystemBuilder systemBuilder;
	systemBuilder.setLogHandler(&logHandler);
	SystemLogger systemLogger;
	systemLogger.setLogHandler(&logHandler);
	SystemGenerator systemGenerator;
	systemGenerator.setLogHandler(&logHandler);
	int result = 0;
	try
	{
		systemDatabase.loadFromConfigFile(ConfigPath);
		systemDatabase.loadSelectionTables();
		systemDatabase.loadVmms();
		systemDatabase.checkSignalsInVmms();
		systemDatabase.checkSignalMetaData();
		systemBuilder.build(systemDatabase);
		systemLogger.logSystem(systemBuilder._system);
		const DateTime generationTime = DateTime::now();
		const std::filesystem::path outputPath = std::filesystem::path(ConfigPath).parent_path() / OutputFolder;
		systemGenerator.generate(systemBuilder._system, generationTime);
		systemLogger.logTraceFileSummary(systemBuilder._system);
		systemLogger.logStandardTraceSummary(systemBuilder._system);
		systemLogger.logTriggerSummary(systemBuilder._system);
		systemLogger.logVoiceToCanSummary(systemBuilder._system);
		systemGenerator.writeFiles(outputPath);
		systemGenerator.writeLogFile(systemBuilder._system, generationTime, logHandler._text, outputPath);
	}
	catch (const std::exception & error)
	{
		logHandler.logError(std::string("CodeGenerator: ") + error.what());
		result = 1;
	}
	return result;
}
