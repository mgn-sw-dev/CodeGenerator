#include <CodeGenerator/Core/System/GpsInterval.h>

namespace CodeGenerator::Core::System
{
	GpsInterval::GpsInterval()
		: TraceFileInterval(SystemConstants::IntervalId::Gps, "Gps interval")
	{
	}

	TraceIntervalSize GpsInterval::calculatePayloadSize(const GeneratorSystem &) const
	{
		constexpr uint32_t size_byte = GpsInterval::UsedCoordinatesSize_byte + GpsInterval::EdgeCoordinatesSize_byte;
		TraceIntervalSize result;
		result._max_byte = size_byte;
		result._min_byte = size_byte;
		return result;
	}
}
