#include <OptiScan/Core/System/TraceInterval.h>

namespace OptiScan::Core::System
{
	TimedTraceInterval::TimedTraceInterval()
		: TraceInterval()
		, _frequency_Hz(0.0)
	{
	}

	TimedTraceInterval::TimedTraceInterval(uint8_t id)
		: TraceInterval(id)
		, _frequency_Hz(0.0)
	{
	}

	TraceInterval::TraceInterval()
		: _id(0)
	{
	}

	TraceInterval::TraceInterval(uint8_t id)
		: _id(id)
	{
	}
}
