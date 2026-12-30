#include <CodeGenerator/Core/System/CanBusLoadInterval.h>
#include <CodeGenerator/Core/System/GeneratorSystem.h>

namespace CodeGenerator::Core::System
{
	CanBusLoadInterval::CanBusLoadInterval()
		: TraceFileInterval(SystemConstants::IntervalId::CanBusLoad, "Can bus load interval")
	{
	}

	TraceIntervalSize CanBusLoadInterval::calculatePayloadSize(const GeneratorSystem & system) const
	{
		const uint32_t busCount = static_cast<uint32_t>(system._canBusses.size());
		// One byte per hardware id up to the highest one, ids without bus are written as invalid.
		const uint32_t validSize_byte = system.canHardwareIdMax() * CanBusLoadInterval::ValidSize_byte;
		TraceIntervalSize result;
		result._max_byte = validSize_byte + busCount * CanBusLoadInterval::BusLoadSize_byte;
		result._min_byte = validSize_byte;
		// Without any valid bus load the interval is not written at all.
		if (busCount > 0)
		{
			result._min_byte += CanBusLoadInterval::BusLoadSize_byte;
		}
		return result;
	}
}
