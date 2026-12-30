#include <CodeGenerator/Core/System/IntervalLayout.h>
#include <CodeGenerator/Core/System/LinBus.h>

using namespace std;

namespace CodeGenerator::Core::System
{
	LinBus::LinBus()
		: _baudRate(0)
		, _comment()
		, _frames()
		, _hardwareId(0)
		, _name()
	{
	}

	string LinBus::hardwareName() const
	{
		return "Lin" + to_string(this->_hardwareId);
	}

	LinFrame::LinFrame()
		: _byteLength(0)
		, _id(0)
		, _name()
		, _signals()
	{
	}

	LinSignal::LinSignal()
		: _bitLength(0)
		, _displayName()
		, _name()
		, _startBit(0)
		, _values()
	{
	}

	bool LinSignalRef::operator==(const LinSignalRef & other) const
	{
		return this->_busIndex == other._busIndex
			&& this->_frameIndex == other._frameIndex
			&& this->_signalIndex == other._signalIndex;
	}

	LinTraceInterval::LinTraceInterval()
		: TraceFileInterval("Lin interval")
		, _signals()
	{
	}

	TraceIntervalSize LinTraceInterval::calculatePayloadSize(const GeneratorSystem & system) const
	{
		const LinIntervalLayout layout(system, *this);
		TraceIntervalSize result;
		result._max_byte = layout._dataSize_byte;
		result._min_byte = layout._dataSize_byte;
		return result;
	}

	string LinTraceInterval::detailStringForLog(const GeneratorSystem &) const
	{
		return "\n\t\t- Signals: " + to_string(this->_signals.size());
	}
}
