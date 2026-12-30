#include <CodeGenerator/View/Gui/GuiLogHandler.h>

using namespace std;

namespace CodeGenerator::View::Gui
{
	GuiLogHandler::GuiLogHandler(QObject * parent)
		: QObject(parent)
	{
	}

	void GuiLogHandler::log(const string & message)
	{
		emit this->messageLogged(LogLevel::Plain, QString::fromStdString(message));
	}

	void GuiLogHandler::logError(const string & message)
	{
		emit this->messageLogged(LogLevel::Error, QString::fromStdString(LogHandler::ErrorPrefix + message));
	}

	void GuiLogHandler::logInfo(const string & message)
	{
		emit this->messageLogged(LogLevel::Info, QString::fromStdString(LogHandler::InfoPrefix + message));
	}

	void GuiLogHandler::logWarning(const string & message)
	{
		emit this->messageLogged(LogLevel::Warning, QString::fromStdString(LogHandler::WarningPrefix + message));
	}

}
