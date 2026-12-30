#include <CodeGenerator/Core/System/SystemBuilderBase.h>

using namespace CodeGenerator::Core::Log;
using namespace std;

namespace CodeGenerator::Core::System
{
	SystemBuilderBase::SystemBuilderBase()
		: _logHandler(nullptr)
	{
	}

	void SystemBuilderBase::logInfo(const string & message) const
	{
		if (this->_logHandler != nullptr)
		{
			this->_logHandler->logInfo(message);
		}
	}

	void SystemBuilderBase::logWarning(const string & message) const
	{
		if (this->_logHandler != nullptr)
		{
			this->_logHandler->logWarning(message);
		}
	}

	void SystemBuilderBase::setLogHandler(LogHandler * logHandler)
	{
		this->_logHandler = logHandler;
	}
}
