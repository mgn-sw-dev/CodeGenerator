#include <OptiScan/Core/Log/LogHandler.h>
#include <OptiScan/Core/System/DebugInterval.h>
#include <OptiScan/Core/System/GeneratorSystem.h>

using namespace OptiScan::Core::Log;
using namespace std;

namespace OptiScan::Core::System
{
	DebugInterval::DebugInterval()
		: TraceFileInterval(SystemConstants::IntervalId::Debug, "Debug interval")
		, _vinIncluded(false)
	{
	}

	TraceIntervalSize DebugInterval::calculatePayloadSize(const GeneratorSystem & system) const
	{
		const size_t busSize_byte = system._canBusses.size() * DebugInterval::CanBusStatusSize_byte
			+ (system._linBusses.size() + system._xcpBusses.size()) * DebugInterval::BusStatusSize_byte;
		TraceIntervalSize result;
		result._max_byte = static_cast<uint32_t>(busSize_byte);
		result._min_byte = static_cast<uint32_t>(busSize_byte);
		if (this->_vinIncluded)
		{
			result._max_byte += DebugInterval::VinIncludedSize_byte + DebugInterval::VinSize_byte;
			result._min_byte += DebugInterval::VinIncludedSize_byte;
		}
		return result;
	}

	string DebugInterval::detailStringForLog(const GeneratorSystem &) const
	{
		return "\n\t\t- Include VIN: " + LogHandler::boolToString(this->_vinIncluded);
	}
}
