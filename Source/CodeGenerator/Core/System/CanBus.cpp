#include <CodeGenerator/Core/System/CanBus.h>
#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <CodeGenerator/Core/System/SystemConstants.h>

using namespace std;

namespace CodeGenerator::Core::System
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
		: TraceFileInterval("Can interval")
		, _includeOnlyValidData(false)
		, _signals()
	{
	}

	TraceIntervalSize CanTraceInterval::calculatePayloadSize(const GeneratorSystem & system) const
	{
		const uint32_t validSize_bit = static_cast<uint32_t>(this->_signals.size()) * CanTraceInterval::ValidSize_bit;
		uint32_t signalSize_bit = 0;
		for (const CanSignalRef & signalRef : this->_signals)
		{
			signalSize_bit += system.canSignal(signalRef)._bitLength;
		}
		TraceIntervalSize result;
		result._max_byte = CanTraceInterval::toByteSize(validSize_bit + signalSize_bit);
		result._min_byte = CanTraceInterval::toByteSize(validSize_bit);
		return result;
	}

	string CanTraceInterval::detailStringForLog(const GeneratorSystem &) const
	{
		return "\n\t\t- Signals: " + to_string(this->_signals.size());
	}

	uint32_t CanTraceInterval::toByteSize(uint32_t size_bit)
	{
		return (size_bit + SystemConstants::BitsPerByte - 1) / SystemConstants::BitsPerByte;
	}
}
