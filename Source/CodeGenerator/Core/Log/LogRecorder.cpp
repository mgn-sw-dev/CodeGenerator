#include <CodeGenerator/Core/Log/LogRecorder.h>

using namespace std;

namespace CodeGenerator::Core::Log
{
	LogRecorder::LogRecorder(LogHandler * logHandler)
		: _text()
		, _logHandler(logHandler)
	{
	}

	void LogRecorder::addLine(const string & line)
	{
		this->_text += line + "\n";
	}

	void LogRecorder::log(const string & message)
	{
		this->addLine(message);
		if (this->_logHandler != nullptr)
		{
			this->_logHandler->log(message);
		}
	}

	void LogRecorder::logError(const string & message)
	{
		this->addLine(LogHandler::ErrorPrefix + message);
		if (this->_logHandler != nullptr)
		{
			this->_logHandler->logError(message);
		}
	}

	void LogRecorder::logInfo(const string & message)
	{
		this->addLine(LogHandler::InfoPrefix + message);
		if (this->_logHandler != nullptr)
		{
			this->_logHandler->logInfo(message);
		}
	}

	void LogRecorder::logWarning(const string & message)
	{
		this->addLine(LogHandler::WarningPrefix + message);
		if (this->_logHandler != nullptr)
		{
			this->_logHandler->logWarning(message);
		}
	}
}
