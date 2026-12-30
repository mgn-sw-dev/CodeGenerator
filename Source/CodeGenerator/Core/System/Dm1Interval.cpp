#include <CodeGenerator/Core/System/Dm1Interval.h>

namespace CodeGenerator::Core::System
{
	Dm1Interval::Dm1Interval()
		: TraceFileInterval(SystemConstants::IntervalId::Dm1, "Dm1 interval")
	{
	}

	TraceIntervalSize Dm1Interval::calculatePayloadSize(const GeneratorSystem &) const
	{
		const uint32_t controlUnitCount = static_cast<uint32_t>(SystemConstants::Dm1FaultCode::ControlUnitNames.size());
		const uint32_t faultCodeCount = controlUnitCount * SystemConstants::Dm1FaultCode::CountPerControlUnit;
		TraceIntervalSize result;
		result._max_byte = faultCodeCount * (Dm1Interval::ValidSize_byte + Dm1Interval::ValuesSize_byte);
		result._min_byte = faultCodeCount * Dm1Interval::ValidSize_byte;
		return result;
	}
}
