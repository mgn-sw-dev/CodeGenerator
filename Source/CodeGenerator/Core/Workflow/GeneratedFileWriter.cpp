#include <CodeGenerator/Core/Workflow/GeneratedFileWriter.h>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>

using namespace CodeGenerator::Core::Generator;
using namespace CodeGenerator::Core::Log;
using namespace std;

namespace CodeGenerator::Core::Workflow
{
	GeneratedFileWriter::GeneratedFileWriter(shared_ptr<const GenerationResult> result, LogHandler * logHandler)
		: _logRecorder(logHandler)
		, _result(move(result))
	{
	}

	void GeneratedFileWriter::writeAll(const OutputFolders & folders)
	{
		this->writeFiles(GeneratedFileType::Firmware, folders._firmware);
		this->writeSpecification(folders._specification);
	}

	void GeneratedFileWriter::writeFile(const GeneratedFile & file, const filesystem::path & folder)
	{
		const string byteOrderMark = "\xEF\xBB\xBF";
		filesystem::create_directories(folder);
		const filesystem::path filePath = folder / file._name;
		ofstream stream(filePath, ios::binary | ios::trunc);
		stream << byteOrderMark << file._content;
		stream.close();
		if (stream.fail())
		{
			throw runtime_error("GeneratedFileWriter::writeFile: " + filePath.string() + " cannot be written");
		}
		this->_logRecorder.logInfo("File generated: " + filePath.string());
	}

	void GeneratedFileWriter::writeFiles(GeneratedFileType type, const filesystem::path & folder)
	{
		for (const GeneratedFile & file : this->_result->_files)
		{
			if (file._type == type)
			{
				this->writeFile(file, folder);
			}
		}
	}

	void GeneratedFileWriter::writeFirmware(const filesystem::path & folder)
	{
		this->writeFiles(GeneratedFileType::Firmware, folder);
	}

	void GeneratedFileWriter::writeLog(const filesystem::path & folder)
	{
		GeneratedFile file;
		file._content = this->_result->_log + this->_logRecorder._text;
		file._name = this->_result->_logFileName;
		file._type = GeneratedFileType::Specification;
		this->writeFile(file, folder);
	}

	void GeneratedFileWriter::writeSpecification(const filesystem::path & folder)
	{
		this->writeFiles(GeneratedFileType::Specification, folder);
		this->writeLog(folder);
	}

}
