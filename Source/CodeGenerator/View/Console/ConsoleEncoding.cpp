#include <CodeGenerator/View/Console/ConsoleEncoding.h>
#ifdef _WIN32
#	include <windows.h>
#endif

namespace CodeGenerator::View::Console
{
	ConsoleEncoding::ConsoleEncoding()
		: _previousCodePage(0)
	{
#ifdef _WIN32
		this->_previousCodePage = GetConsoleOutputCP();
		SetConsoleOutputCP(CP_UTF8);
#endif
	}

	ConsoleEncoding::~ConsoleEncoding()
	{
#ifdef _WIN32
		if (this->_previousCodePage != 0)
		{
			SetConsoleOutputCP(this->_previousCodePage);
		}
#endif
	}

}
