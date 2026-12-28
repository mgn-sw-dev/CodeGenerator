#include <OptiScan/Core/Generator/FirmwareGeneratorCan.h>
#include <OptiScan/Core/Generator/TemplateRenderer.h>
#include <OptiScan/Core/System/SystemConstants.h>
#include <stdexcept>

using namespace OptiScan::Core::System;
using namespace nlohmann;
using namespace std;

namespace OptiScan::Core::Generator
{
	string FirmwareGeneratorCan::byteOrder(const CanSignal & signal)
	{
		string result = "LittleEndian";
		if (signal._isBigEndian)
		{
			result = "BigEndian";
		}
		return result;
	}

	void FirmwareGeneratorCan::checkBitLength(const CanBus & bus, const CanMessage & message, const CanSignal & signal)
	{
		if (signal._bitLength > SystemConstants::CanSignalBitLengthMax)
		{
			throw runtime_error("FirmwareGeneratorCan::checkBitLength: " + bus._name + ": " + message._name + ": "
				+ signal._name + " has " + to_string(signal._bitLength) + " bits, the maximum is "
				+ to_string(SystemConstants::CanSignalBitLengthMax));
		}
	}

	json FirmwareGeneratorCan::createBusData(const GeneratorSystem & system)
	{
		vector<CanIntervalLayout> layouts;
		for (const CanTraceInterval & interval : system._canIntervals)
		{
			layouts.emplace_back(system, interval);
		}
		json result = json::array();
		for (size_t busIndex = 0; busIndex < system._canBusses.size(); busIndex++)
		{
			const CanBus & bus = system._canBusses[busIndex];
			json busData;
			busData["baudRate"] = bus._baudRate;
			busData["hardware"] = bus.hardwareName();
			busData["isFd"] = bus._dataBaudRate.has_value();
			busData["messages"] = json::array();
			busData["name"] = bus._name;
			if (bus._dataBaudRate.has_value())
			{
				busData["dataBaudRate"] = *bus._dataBaudRate;
			}
			for (size_t messageIndex = 0; messageIndex < bus._messages.size(); messageIndex++)
			{
				busData["messages"].push_back(FirmwareGeneratorCan::createMessageData(system, busIndex, messageIndex, layouts));
			}
			result.push_back(busData);
		}
		return result;
	}

	json FirmwareGeneratorCan::createIntervalData(const GeneratorSystem & system)
	{
		json result = json::array();
		for (const CanTraceInterval & interval : system._canIntervals)
		{
			const CanIntervalLayout layout(system, interval);
			json intervalData;
			intervalData["frequency_Hz"] = TemplateRenderer::numberToString(interval._frequency_Hz);
			intervalData["id"] = interval._id;
			intervalData["messageDataSize"] = layout._dataSize_byte;
			intervalData["messages"] = json::array();
			intervalData["signals"] = json::array();
			for (const CanIntervalMessage & intervalMessage : layout._messages)
			{
				const CanBus & bus = system._canBusses.at(intervalMessage._busIndex);
				const CanMessage & message = bus._messages.at(intervalMessage._messageIndex);
				json messageData;
				messageData["busName"] = bus._name;
				messageData["byteLength"] = message._byteLength;
				messageData["name"] = message._name;
				messageData["offset"] = intervalMessage._offset;
				FirmwareGeneratorCan::setMultiplexorSwitchValue(messageData, intervalMessage._multiplexorSwitchValue);
				intervalData["messages"].push_back(messageData);
			}

			// The firmware writes a valid bit in front of every signal.
			uint32_t bitSize = 0;
			for (const CanSignalRef & signalRef : interval._signals)
			{
				const CanBus & bus = system.canBus(signalRef);
				const CanMessage & message = system.canMessage(signalRef);
				const CanSignal & signal = system.canSignal(signalRef);
				FirmwareGeneratorCan::checkBitLength(bus, message, signal);
				json signalData;
				signalData["bitLength"] = signal._bitLength;
				signalData["busName"] = bus._name;
				signalData["byteOrder"] = FirmwareGeneratorCan::byteOrder(signal);
				signalData["messageByteLength"] = message._byteLength;
				signalData["messageName"] = message._name;
				signalData["messageOffset"] = layout.findMessage(signalRef, signal._multiplexorSwitchValue)->_offset;
				signalData["name"] = signal._name;
				signalData["offset"] = bitSize;
				signalData["startBit"] = signal._startBit;
				FirmwareGeneratorCan::setMultiplexorSwitchValue(signalData, signal._multiplexorSwitchValue);
				intervalData["signals"].push_back(signalData);
				bitSize += signal._bitLength + 1;
			}
			const uint32_t byteSize = (bitSize + 7) / 8;
			intervalData["signalBitSize"] = bitSize;
			intervalData["signalByteSize"] = byteSize;
			intervalData["signalPadBitSize"] = byteSize * 8 - bitSize;
			result.push_back(intervalData);
		}
		return result;
	}

	json FirmwareGeneratorCan::createMessageData(const GeneratorSystem & system, size_t busIndex, size_t messageIndex,
		const vector<CanIntervalLayout> & layouts)
	{
		const CanBus & bus = system._canBusses.at(busIndex);
		const CanMessage & message = bus._messages.at(messageIndex);
		json result;
		result["byteLength"] = message._byteLength;
		result["entries"] = json::array();
		result["id"] = message._id;
		result["isMultiplexed"] = message._multiplexorIndex.has_value();
		result["name"] = message._name;
		if (message._multiplexorIndex.has_value())
		{
			const CanSignal & multiplexor = message._signals.at(*message._multiplexorIndex);
			FirmwareGeneratorCan::checkBitLength(bus, message, multiplexor);
			result["multiplexor"]["bitLength"] = multiplexor._bitLength;
			result["multiplexor"]["byteOrder"] = FirmwareGeneratorCan::byteOrder(multiplexor);
			result["multiplexor"]["startBit"] = multiplexor._startBit;
		}
		for (size_t intervalIndex = 0; intervalIndex < layouts.size(); intervalIndex++)
		{
			for (const CanIntervalMessage & intervalMessage : layouts[intervalIndex]._messages)
			{
				if (intervalMessage._busIndex == busIndex && intervalMessage._messageIndex == messageIndex)
				{
					json entry;
					entry["intervalIndex"] = intervalIndex;
					entry["intervalOffset"] = intervalMessage._offset;
					FirmwareGeneratorCan::setMultiplexorSwitchValue(entry, intervalMessage._multiplexorSwitchValue);
					result["entries"].push_back(entry);
				}
			}
		}
		return result;
	}

	void FirmwareGeneratorCan::setMultiplexorSwitchValue(json & data, const optional<uint32_t> & multiplexorSwitchValue)
	{
		data["isMultiplexed"] = multiplexorSwitchValue.has_value();
		if (multiplexorSwitchValue.has_value())
		{
			data["multiplexorSwitchValue"] = *multiplexorSwitchValue;
		}
	}
}
