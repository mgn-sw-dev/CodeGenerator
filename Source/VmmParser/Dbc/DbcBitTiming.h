#pragma once

#include <cstdint>

namespace VmmParser::Dbc
{
	class DbcBitTiming
	{
	public:
		uint32_t _baudrate = 0;
		uint32_t _btr1 = 0;
		uint32_t _btr2 = 0;
		/** */
		DbcBitTiming() = default;
		/** */
		bool hasNonZero() const;
	};

}
