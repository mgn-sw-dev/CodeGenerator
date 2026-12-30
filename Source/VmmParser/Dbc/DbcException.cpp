
#include <VmmParser/Dbc/DbcException.h>

namespace VmmParser::Dbc
{
	DbcFormatException::DbcFormatException(const std::string & message)
		: std::runtime_error(message)
	{
	}

	DbcInvalidOperationException::DbcInvalidOperationException(const std::string & message)
		: std::logic_error(message)
	{
	}
}
