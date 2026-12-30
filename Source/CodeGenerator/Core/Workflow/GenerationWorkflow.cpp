#include <CodeGenerator/Core/Common/DateTime.h>
#include <CodeGenerator/Core/Common/VersionInfo.h>
#include <CodeGenerator/Core/Database/SystemDatabase.h>
#include <CodeGenerator/Core/Generator/SystemGenerator.h>
#include <CodeGenerator/Core/Log/LogRecorder.h>
#include <CodeGenerator/Core/System/SystemBuilder.h>
#include <CodeGenerator/Core/System/SystemLogger.h>
#include <CodeGenerator/Core/Workflow/GenerationWorkflow.h>
#include <VmmParser/Common/VersionInfo.h>

using namespace CodeGenerator::Core::Common;
using namespace CodeGenerator::Core::Database;
using namespace CodeGenerator::Core::Generator;
using namespace CodeGenerator::Core::Log;
using namespace CodeGenerator::Core::System;
using namespace std;

namespace CodeGenerator::Core::Workflow
{
	GenerationWorkflow::GenerationWorkflow()
		: _logHandler(nullptr)
	{
	}

	void GenerationWorkflow::run(const GenerationSettings & settings) const
	{
		LogRecorder logRecorder(this->_logHandler);
		logRecorder.log(DateTime::now().toString());
		logRecorder.logInfo("CodeGenerator " + CodeGenerator::Core::Common::VersionInfo::version() +
							", VmmParser " + VmmParser::Common::VersionInfo::version());

		SystemDatabase systemDatabase;
		systemDatabase.setAcceptDbcDeviations(settings._acceptDbcDeviations);
		systemDatabase.setCheckSignalMetaData(settings._checkSignalMetaData);
		systemDatabase.setIgnoreSignalErrors(settings._ignoreSignalErrors);
		systemDatabase.setLogHandler(&logRecorder);
		systemDatabase.loadFromConfigFile(settings._configPath.string());
		systemDatabase.loadSelectionTables();
		systemDatabase.loadVmms();
		systemDatabase.checkSignalsInVmms();
		systemDatabase.checkSignalMetaData();

		SystemBuilder systemBuilder;
		systemBuilder.setLogHandler(&logRecorder);
		systemBuilder.build(systemDatabase);
		SystemLogger systemLogger;
		systemLogger.setLogHandler(&logRecorder);
		systemLogger.logSystem(systemBuilder._system);

		const DateTime generationTime = DateTime::now();
		SystemGenerator systemGenerator;
		systemGenerator.setLogHandler(&logRecorder);
		systemGenerator.generate(systemBuilder._system, generationTime);
		systemLogger.logTraceFileSummary(systemBuilder._system);
		systemLogger.logStandardTraceSummary(systemBuilder._system);
		systemLogger.logTriggerSummary(systemBuilder._system);
		systemLogger.logVoiceToCanSummary(systemBuilder._system);
		systemGenerator.writeFiles(settings._outputPath);
		systemGenerator.writeLogFile(systemBuilder._system, generationTime, logRecorder._text, settings._outputPath);
	}

	void GenerationWorkflow::setLogHandler(LogHandler * logHandler)
	{
		this->_logHandler = logHandler;
	}

}
