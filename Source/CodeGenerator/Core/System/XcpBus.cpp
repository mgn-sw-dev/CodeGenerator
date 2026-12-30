#include <CodeGenerator/Core/System/IntervalLayout.h>
#include <CodeGenerator/Core/System/XcpBus.h>
#include <set>
#include <utility>

using namespace std;

namespace CodeGenerator::Core::System
{
	XcpBus::XcpBus()
		: _baudRate(0)
		, _hardwareId(0)
		, _masterCanId(0)
		, _masterCanIdIsExtended(false)
		, _name()
		, _pollLists()
		, _signals()
		, _slaveCanId(0)
		, _slaveCanIdIsExtended(false)
		, _t1_ms(0)
		, _t2_ms(0)
		, _t3_ms(0)
		, _t4_ms(0)
		, _t5_ms(0)
		, _t6_ms(0)
		, _t7_ms(0)
		, _usesSeedAndKey(false)
	{
	}

	string XcpBus::hardwareName() const
	{
		return "Can" + to_string(this->_hardwareId);
	}

	uint32_t XcpBus::odtAddress(const XcpOdt & odt) const
	{
		uint32_t result = 0;
		if (!odt._entries.empty())
		{
			const XcpOdtEntry & entry = odt._entries.front();
			result = this->_signals.at(entry._signalIndex)._ecuAddress + entry._signalOffset;
		}
		return result;
	}

	XcpOdt::XcpOdt()
		: _entries()
	{
	}

	uint32_t XcpOdt::size() const
	{
		uint32_t result = 0;
		for (const XcpOdtEntry & entry : this->_entries)
		{
			result += entry._size;
		}
		return result;
	}

	XcpOdtEntry::XcpOdtEntry()
		: _signalIndex(0)
		, _signalOffset(0)
		, _size(0)
	{
	}

	bool XcpOdtRef::operator==(const XcpOdtRef & other) const
	{
		return this->_busIndex == other._busIndex
			&& this->_odtIndex == other._odtIndex
			&& this->_pollListIndex == other._pollListIndex;
	}

	XcpPollList::XcpPollList()
		: _intervalTime_ms(0)
		, _odts()
	{
	}

	XcpSignal::XcpSignal()
		: _comment()
		, _conversion()
		, _dataType(XcpDataType::None)
		, _displayName()
		, _ecuAddress(0)
		, _elementCount(1)
		, _lowerLimit(0.0)
		, _name()
		, _physicalUnit()
		, _upperLimit(0.0)
	{
	}

	uint32_t XcpSignal::elementSize() const
	{
		uint32_t result = 0;
		switch (this->_dataType)
		{
		case XcpDataType::Int8:
		case XcpDataType::UInt8:
			result = 1;
			break;
		case XcpDataType::Int16:
		case XcpDataType::UInt16:
			result = 2;
			break;
		case XcpDataType::Float32:
		case XcpDataType::Int32:
		case XcpDataType::UInt32:
			result = 4;
			break;
		case XcpDataType::None:
			break;
		}
		return result;
	}

	uint32_t XcpSignal::size() const
	{
		return this->elementSize() * this->_elementCount;
	}

	XcpTraceInterval::XcpTraceInterval()
		: TraceFileInterval("Xcp interval")
		, _odts()
	{
	}

	TraceIntervalSize XcpTraceInterval::calculatePayloadSize(const GeneratorSystem & system) const
	{
		const XcpIntervalLayout layout(system, *this);
		TraceIntervalSize result;
		result._max_byte = layout._dataSize_byte;
		result._min_byte = layout._dataSize_byte;
		return result;
	}

	string XcpTraceInterval::detailStringForLog(const GeneratorSystem & system) const
	{
		return "\n\t\t- Signals: " + to_string(this->signalCount(system))
			+ "\n\t\t- Odts: " + to_string(this->_odts.size());
	}

	size_t XcpTraceInterval::signalCount(const GeneratorSystem & system) const
	{
		// Bus and signal index
		set<pair<size_t, size_t>> signals;
		for (const XcpOdtRef & odtRef : this->_odts)
		{
			for (const XcpOdtEntry & entry : system.xcpOdt(odtRef)._entries)
			{
				signals.emplace(odtRef._busIndex, entry._signalIndex);
			}
		}
		return signals.size();
	}
}
