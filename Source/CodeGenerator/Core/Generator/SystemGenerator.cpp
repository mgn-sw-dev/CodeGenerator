#include <CodeGenerator/Core/Generator/FirmwareGenerator.h>
#include <CodeGenerator/Core/Generator/ProjectHeaderGenerator.h>
#include <CodeGenerator/Core/Generator/SpecificationGenerator.h>
#include <CodeGenerator/Core/Generator/SystemGenerator.h>
#include <fstream>
#include <stdexcept>

using namespace CodeGenerator::Core::Common;
using namespace CodeGenerator::Core::Log;
using namespace CodeGenerator::Core::System;
using namespace std;

namespace CodeGenerator::Core::Generator
{
	SystemGenerator::SystemGenerator()
		: _files()
		, _logHandler(nullptr)
	{
	}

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

	void SystemGenerator::setLogHandler(LogHandler * logHandler)
	{
		if (logHandler != nullptr)
		{
			this->_logHandler = logHandler;
		}
	}

	void SystemGenerator::writeFile(const GeneratedFile & file, const filesystem::path & directory) const
	{
		const string byteOrderMark = "\xEF\xBB\xBF";
		filesystem::create_directories(directory);
		const filesystem::path filePath = directory / file._name;
		ofstream stream(filePath, ios::binary | ios::trunc);
		stream << byteOrderMark << file._content;
		stream.close();
		if (stream.fail())
		{
			throw runtime_error("SystemGenerator::writeFile: " + filePath.string() + " cannot be written");
		}
		if (this->_logHandler != nullptr)
		{
			this->_logHandler->logInfo("File generated: " + filePath.string());
		}
	}

	void SystemGenerator::writeFiles(const filesystem::path & firmwareDirectory, const filesystem::path & specificationDirectory) const
	{
		for (const GeneratedFile & file : this->_files)
		{
			switch (file._type)
			{
			case GeneratedFileType::Firmware:
				this->writeFile(file, firmwareDirectory);
				break;
			case GeneratedFileType::Specification:
				this->writeFile(file, specificationDirectory);
				break;
			}
		}
	}

	void SystemGenerator::writeLogFile(const GeneratorSystem & system, const DateTime & time, const string & log,
		const filesystem::path & directory) const
	{
		GeneratedFile file;
		file._content = log;
		file._type = GeneratedFileType::Specification;
		file._name = SystemGenerator::LogFileNamePrefix + system._projectInfo.systemNameWithGeneration() + "-"
			+ system._projectInfo._systemVersion.toString() + "-" + time._date.toString() + SystemGenerator::LogFileExtension;
		this->writeFile(file, directory);
	}
}
