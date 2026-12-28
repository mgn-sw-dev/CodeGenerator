#include <OptiScan/Core/Generator/FirmwareGenerator.h>
#include <OptiScan/Core/Generator/SpecificationGenerator.h>
#include <OptiScan/Core/Generator/SystemGenerator.h>
#include <fstream>
#include <stdexcept>

using namespace OptiScan::Core::Common;
using namespace OptiScan::Core::System;
using namespace std;

namespace OptiScan::Core::Generator
{
	SystemGenerator::SystemGenerator()
		: _files()
		, _logHandler(nullptr)
	{
	}

	void SystemGenerator::generate(const GeneratorSystem & system, const DateTime & time)
	{
		this->_files.clear();
		GeneratedFile firmware;
		firmware._content = FirmwareGenerator::generateContent(system, time._date);
		firmware._name = FirmwareGenerator::fileName(system);
		this->_files.push_back(firmware);
		GeneratedFile specification;
		specification._content = SpecificationGenerator::generateContent(system, time);
		specification._name = SpecificationGenerator::fileName(system, time._date);
		this->_files.push_back(specification);
	}

	void SystemGenerator::setLogHandler(LogHandler * logHandler)
	{
		if (logHandler != nullptr)
		{
			this->_logHandler = logHandler;
		}
	}

	void SystemGenerator::writeFiles(const filesystem::path & directory) const
	{
		const string byteOrderMark = "\xEF\xBB\xBF";
		filesystem::create_directories(directory);
		for (const GeneratedFile & file : this->_files)
		{
			const filesystem::path filePath = directory / file._name;
			ofstream stream(filePath, ios::binary | ios::trunc);
			stream << byteOrderMark << file._content;
			stream.close();
			if (stream.fail())
			{
				throw runtime_error("SystemGenerator::writeFiles: " + filePath.string() + " cannot be written");
			}
			if (this->_logHandler != nullptr)
			{
				this->_logHandler->logInfo("File generated: " + filePath.string());
			}
		}
	}
}
