#include <CodeGenerator/Core/Log/LogHandler.h>
#include <chrono>
#include <iomanip>
#include <sstream>

using namespace std;

namespace CodeGenerator::Core::Log
{

	string LogHandler::boolToString(bool value)
	{
		string result = "false";
		if (value)
		{
			result = "true";
		}
		return result;
	}

	std::string LogHandler::doubleToString(double value, int precision)
	{
		ostringstream oss;
		oss << fixed << setprecision(precision) << value;
		return oss.str();
	}

	std::string LogHandler::rangeToString(const std::string & min, const std::string & max)
	{
		std::string result = max;
		if (min != max)
		{
			result = min + " - " + max;
		}
		return result;
	}

}
