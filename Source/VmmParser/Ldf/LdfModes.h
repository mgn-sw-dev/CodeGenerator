#pragma once

namespace VmmParser::Ldf
{
	struct LdfModes
	{
		bool _allowSignalEncodingType32 = false;
		bool _allowSignalWithoutSubscriber = false;
		/** */
		LdfModes() = default;
	};
}
