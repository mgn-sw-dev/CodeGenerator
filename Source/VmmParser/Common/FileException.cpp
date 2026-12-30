
#include <VmmParser/Common/FileException.h>

namespace VmmParser::Common
{
	FormatException::FormatException(const std::string & message)
		: std::runtime_error(message)
	{
	}

	InvalidOperationException::InvalidOperationException(const std::string & message)
		: std::logic_error(message)
	{
	}
}
