#pragma once

#include <VmmParser/A2l/A2lScanner.h>

namespace VmmParser::A2l
{
	/** Settings applied to the parser before @ref A2lParser::parse is called. */
	struct A2lOptions
	{
		A2lScannerCompatStyles _compatStyles;
		/** */
		A2lOptions() = default;
	};

}
