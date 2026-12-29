#include <OptiScan/Core/Generator/IntervalLayout.h>
#include <OptiScan/Core/System/SystemConstants.h>
#include <algorithm>

using namespace OptiScan::Core::System;
using namespace std;

namespace OptiScan::Core::Generator
{
	CanIntervalLayout::CanIntervalLayout(const GeneratorSystem & system, const CanTraceInterval & interval)
		: _dataSize_byte(0)
		, _messages()
	{
		for (const CanSignalRef & signalRef : interval._signals)
		{
			const optional<uint32_t> & multiplexorSwitchValue = system.canSignal(signalRef)._multiplexorSwitchValue;
			if (this->findMessage(signalRef, multiplexorSwitchValue) == nullptr)
			{
				CanIntervalMessage message;
				message._busIndex = signalRef._busIndex;
				message._messageIndex = signalRef._messageIndex;
				message._multiplexorSwitchValue = multiplexorSwitchValue;
				message._offset = this->_dataSize_byte;
				this->_messages.push_back(message);
				this->_dataSize_byte += SystemConstants::IntervalStatusSize_byte + system.canMessage(signalRef)._byteLength;
			}
		}
	}

	const CanIntervalMessage * CanIntervalLayout::findMessage(const CanSignalRef & signalRef,
		const optional<uint32_t> & multiplexorSwitchValue) const
	{
		const CanIntervalMessage * result = nullptr;
		const auto message = find_if(this->_messages.cbegin(), this->_messages.cend(),
			[&signalRef, &multiplexorSwitchValue](const CanIntervalMessage & candidate)
			{
				return candidate._busIndex == signalRef._busIndex && candidate._messageIndex == signalRef._messageIndex
					&& candidate._multiplexorSwitchValue == multiplexorSwitchValue;
			});
		if (message != this->_messages.cend())
		{
			result = &(*message);
		}
		return result;
	}

	LinIntervalLayout::LinIntervalLayout(const GeneratorSystem & system, const LinTraceInterval & interval)
		: _dataSize_byte(0)
		, _frames()
	{
		for (const LinSignalRef & signalRef : interval._signals)
		{
			if (this->findFrame(signalRef) == nullptr)
			{
				LinIntervalFrame frame;
				frame._busIndex = signalRef._busIndex;
				frame._frameIndex = signalRef._frameIndex;
				frame._offset = this->_dataSize_byte;
				this->_frames.push_back(frame);
				this->_dataSize_byte += SystemConstants::IntervalStatusSize_byte + system.linFrame(signalRef)._byteLength;
			}
		}
	}

	const LinIntervalFrame * LinIntervalLayout::findFrame(const LinSignalRef & signalRef) const
	{
		const LinIntervalFrame * result = nullptr;
		const auto frame = find_if(this->_frames.cbegin(), this->_frames.cend(), [&signalRef](const LinIntervalFrame & candidate)
		{
			return candidate._busIndex == signalRef._busIndex && candidate._frameIndex == signalRef._frameIndex;
		});
		if (frame != this->_frames.cend())
		{
			result = &(*frame);
		}
		return result;
	}

	XcpIntervalLayout::XcpIntervalLayout(const GeneratorSystem & system, const XcpTraceInterval & interval)
		: _dataSize_byte(0)
		, _offsets()
	{
		for (const XcpOdtRef & odtRef : interval._odts)
		{
			this->_offsets.push_back(this->_dataSize_byte);
			this->_dataSize_byte += SystemConstants::IntervalStatusSize_byte + system.xcpOdt(odtRef).size();
		}
	}
}
