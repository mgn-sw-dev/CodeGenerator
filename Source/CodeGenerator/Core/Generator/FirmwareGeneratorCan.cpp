#include <CodeGenerator/Core/Generator/FirmwareGeneratorCan.h>
#include <CodeGenerator/Core/Generator/SystemGeneratorConstants.h>
#include <CodeGenerator/Core/Generator/TemplateRenderer.h>
#include <CodeGenerator/Core/System/SystemConstants.h>
#include <stdexcept>

using namespace CodeGenerator::Core::System;
using namespace nlohmann;
using namespace std;

namespace CodeGenerator::Core::Generator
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
			busData[SystemGeneratorConstants::BaudRate] = bus._baudRate;
			busData[SystemGeneratorConstants::Hardware] = bus.hardwareName();
			busData[SystemGeneratorConstants::IsFd] = bus._dataBaudRate.has_value();
			busData[SystemGeneratorConstants::Messages] = json::array();
			busData[SystemGeneratorConstants::Name] = bus._name;
			if (bus._dataBaudRate.has_value())
			{
				busData[SystemGeneratorConstants::DataBaudRate] = *bus._dataBaudRate;
			}
			for (size_t messageIndex = 0; messageIndex < bus._messages.size(); messageIndex++)
			{
				busData[SystemGeneratorConstants::Messages].push_back(FirmwareGeneratorCan::createMessageData(system, busIndex, messageIndex, layouts));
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
			intervalData[SystemGeneratorConstants::Frequency_Hz] = TemplateRenderer::numberToString(interval._frequency_Hz);
			intervalData[SystemGeneratorConstants::Id] = interval._id;
			intervalData[SystemGeneratorConstants::MessageDataSize] = layout._dataSize_byte;
			intervalData[SystemGeneratorConstants::Messages] = json::array();
			intervalData[SystemGeneratorConstants::Signals] = json::array();
			for (const CanIntervalMessage & intervalMessage : layout._messages)
			{
				const CanBus & bus = system._canBusses.at(intervalMessage._busIndex);
				const CanMessage & message = bus._messages.at(intervalMessage._messageIndex);
				json messageData;
				messageData[SystemGeneratorConstants::BusName] = bus._name;
				messageData[SystemGeneratorConstants::ByteLength] = message._byteLength;
				messageData[SystemGeneratorConstants::Name] = message._name;
				messageData[SystemGeneratorConstants::Offset] = intervalMessage._offset;
				FirmwareGeneratorCan::setMultiplexorSwitchValue(messageData, intervalMessage._multiplexorSwitchValue);
				intervalData[SystemGeneratorConstants::Messages].push_back(messageData);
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
				signalData[SystemGeneratorConstants::BitLength] = signal._bitLength;
				signalData[SystemGeneratorConstants::BusName] = bus._name;
				signalData[SystemGeneratorConstants::ByteOrder] = FirmwareGeneratorCan::byteOrder(signal);
				signalData[SystemGeneratorConstants::MessageByteLength] = message._byteLength;
				signalData[SystemGeneratorConstants::MessageName] = message._name;
				signalData[SystemGeneratorConstants::MessageOffset] = layout.findMessage(signalRef, signal._multiplexorSwitchValue)->_offset;
				signalData[SystemGeneratorConstants::Name] = signal._name;
				signalData[SystemGeneratorConstants::Offset] = bitSize;
				signalData[SystemGeneratorConstants::StartBit] = signal._startBit;
				FirmwareGeneratorCan::setMultiplexorSwitchValue(signalData, signal._multiplexorSwitchValue);
				intervalData[SystemGeneratorConstants::Signals].push_back(signalData);
				bitSize += signal._bitLength + 1;
			}
			const uint32_t byteSize = (bitSize + 7) / 8;
			intervalData[SystemGeneratorConstants::SignalBitSize] = bitSize;
			intervalData[SystemGeneratorConstants::SignalByteSize] = byteSize;
			intervalData[SystemGeneratorConstants::SignalPadBitSize] = byteSize * 8 - bitSize;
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
		result[SystemGeneratorConstants::ByteLength] = message._byteLength;
		result[SystemGeneratorConstants::Entries] = json::array();
		result[SystemGeneratorConstants::Id] = message._id;
		result[SystemGeneratorConstants::IsMultiplexed] = message._multiplexorIndex.has_value();
		result[SystemGeneratorConstants::Name] = message._name;
		if (message._multiplexorIndex.has_value())
		{
			const CanSignal & multiplexor = message._signals.at(*message._multiplexorIndex);
			FirmwareGeneratorCan::checkBitLength(bus, message, multiplexor);
			result[SystemGeneratorConstants::Multiplexor][SystemGeneratorConstants::BitLength] = multiplexor._bitLength;
			result[SystemGeneratorConstants::Multiplexor][SystemGeneratorConstants::ByteOrder] = FirmwareGeneratorCan::byteOrder(multiplexor);
			result[SystemGeneratorConstants::Multiplexor][SystemGeneratorConstants::StartBit] = multiplexor._startBit;
		}
		for (size_t intervalIndex = 0; intervalIndex < layouts.size(); intervalIndex++)
		{
			for (const CanIntervalMessage & intervalMessage : layouts[intervalIndex]._messages)
			{
				if (intervalMessage._busIndex == busIndex && intervalMessage._messageIndex == messageIndex)
				{
					json entry;
					entry[SystemGeneratorConstants::IntervalIndex] = intervalIndex;
					entry[SystemGeneratorConstants::IntervalOffset] = intervalMessage._offset;
					FirmwareGeneratorCan::setMultiplexorSwitchValue(entry, intervalMessage._multiplexorSwitchValue);
					result[SystemGeneratorConstants::Entries].push_back(entry);
				}
			}
		}
		return result;
	}

	void FirmwareGeneratorCan::setMultiplexorSwitchValue(json & data, const optional<uint32_t> & multiplexorSwitchValue)
	{
		data[SystemGeneratorConstants::IsMultiplexed] = multiplexorSwitchValue.has_value();
		if (multiplexorSwitchValue.has_value())
		{
			data[SystemGeneratorConstants::MultiplexorSwitchValue] = *multiplexorSwitchValue;
		}
	}
}
