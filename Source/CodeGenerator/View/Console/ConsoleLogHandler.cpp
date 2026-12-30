
#include <CodeGenerator/View/Console/ConsoleLogHandler.h>
#include <iostream>

using namespace std;

namespace CodeGenerator::View::Console
{
	void ConsoleLogHandler::log(const string & message)
	{
		cout << message << endl;
	}

	void ConsoleLogHandler::logError(const string & message)
	{
		cerr << LogHandler::ErrorPrefix << message << endl;
	}

	void ConsoleLogHandler::logInfo(const string & message)
	{
		cout << LogHandler::InfoPrefix << message << endl;
	}

	void ConsoleLogHandler::logWarning(const string & message)
	{
		cout << LogHandler::WarningPrefix << message << endl;
	}
}
