
#include <VmmParser/Dbc/DbcBitTiming.h>

namespace VmmParser::Dbc
{
	bool DbcBitTiming::hasNonZero() const
	{
		return this->_baudrate != 0
			|| this->_btr1 != 0
			|| this->_btr2 != 0
		;
	}
}