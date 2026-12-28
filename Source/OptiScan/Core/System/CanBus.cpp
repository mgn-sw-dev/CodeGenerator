#include <OptiScan/Core/System/CanBus.h>

using namespace std;

namespace OptiScan::Core::System
{
	CanBus::CanBus()
		: _baudRate(0)
		, _comment()
		, _dataBaudRate()
		, _hardwareId(0)
		, _messages()
		, _name()
	{
	}

	string CanBus::hardwareName() const
	{
		return "Can" + to_string(this->_hardwareId);
	}

	CanMessage::CanMessage()
		: _byteLength(0)
		, _comment()
		, _id(0)
		, _idIsExtended(false)
		, _multiplexorIndex()
		, _name()
		, _signals()
	{
	}

	CanSignal::CanSignal()
		: _bitLength(0)
		, _comment()
		, _displayName()
		, _factor(1.0)
		, _isBigEndian(false)
		, _isSigned(false)
		, _maximum(0.0)
		, _minimum(0.0)
		, _multiplexorSwitchValue()
		, _name()
		, _offset(0.0)
		, _startBit(0)
		, _unit()
		, _valueDescriptions()
	{
	}

	bool CanSignalRef::operator==(const CanSignalRef & other) const
	{
		return this->_busIndex == other._busIndex
			&& this->_messageIndex == other._messageIndex
			&& this->_signalIndex == other._signalIndex;
	}

	CanTraceInterval::CanTraceInterval()
		: TimedTraceInterval()
		, _includeOnlyValidData(false)
		, _signals()
	{
	}
}
