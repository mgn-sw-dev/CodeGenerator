#include <CodeGenerator/Core/Generator/FirmwareGenerator.h>
#include <CodeGenerator/Core/Generator/ProjectHeaderGenerator.h>
#include <CodeGenerator/Core/Generator/SpecificationGenerator.h>
#include <CodeGenerator/Core/Generator/SystemGenerator.h>

using namespace CodeGenerator::Core::Common;
using namespace CodeGenerator::Core::System;
using namespace std;

namespace CodeGenerator::Core::Generator
{
	void SystemGenerator::addFile(GeneratedFileType type, const string & name, const string & content)
	{
		GeneratedFile file;
		file._content = content;
		file._name = name;
		file._type = type;
		this->_files.push_back(file);
	}

	void SystemGenerator::generate(const GeneratorSystem & system, const DateTime & time)
	{
		this->_files.clear();
		this->addFile(GeneratedFileType::Firmware, FirmwareGenerator::fileName(system),
			FirmwareGenerator::generateContent(system, time._date));
		this->addFile(GeneratedFileType::Specification, SpecificationGenerator::fileName(system, time._date),
			SpecificationGenerator::generateContent(system, time));
		if (system._bmiSensor.has_value() || system._pressureSensor.has_value())
		{
			this->addFile(GeneratedFileType::Firmware, ProjectHeaderGenerator::SensorFileName,
				ProjectHeaderGenerator::generateSensor(system, time));
		}
		if (system._standardTrace.has_value())
		{
			this->addFile(GeneratedFileType::Firmware, ProjectHeaderGenerator::StandardTraceFileName,
				ProjectHeaderGenerator::generateStandardTrace(system, time));
		}
		if (system._voiceToCan.has_value())
		{
			this->addFile(GeneratedFileType::Firmware, ProjectHeaderGenerator::VoiceToCanFileName,
				ProjectHeaderGenerator::generateVoiceToCan(system, time));
		}
	}

	string SystemGenerator::logFileName(const GeneratorSystem & system, const Date & date)
	{
		return SystemGenerator::LogFileNamePrefix + system._projectInfo.systemNameWithGeneration() + "-"
			+ system._projectInfo._systemVersion.toString() + "-" + date.toString() + SystemGenerator::LogFileExtension;
	}
}
