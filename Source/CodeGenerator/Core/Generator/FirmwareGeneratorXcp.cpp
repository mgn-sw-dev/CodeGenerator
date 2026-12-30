#include <CodeGenerator/Core/Generator/FirmwareGeneratorXcp.h>
#include <CodeGenerator/Core/Generator/SystemGeneratorConstants.h>
#include <CodeGenerator/Core/Generator/TemplateRenderer.h>
#include <CodeGenerator/Core/System/IntervalLayout.h>
#include <stdexcept>
#include <string>

using namespace CodeGenerator::Core::System;
using namespace nlohmann;
using namespace std;

namespace CodeGenerator::Core::Generator
{
	json FirmwareGeneratorXcp::createBusData(const GeneratorSystem & system)
	{
		const map<OdtKey, OdtPosition> positions = FirmwareGeneratorXcp::findOdtPositions(system);
		json result = json::array();
		for (size_t busIndex = 0; busIndex < system._xcpBusses.size(); busIndex++)
		{
			const XcpBus & bus = system._xcpBusses[busIndex];
			json busData;
			busData[SystemGeneratorConstants::BaudRate] = bus._baudRate;
			busData[SystemGeneratorConstants::Hardware] = bus.hardwareName();
			busData[SystemGeneratorConstants::MasterCanId] = bus._masterCanId;
			busData[SystemGeneratorConstants::Name] = bus._name;
			busData[SystemGeneratorConstants::PollLists] = json::array();
			busData[SystemGeneratorConstants::SlaveCanId] = bus._slaveCanId;
			busData[SystemGeneratorConstants::T1_ms] = bus._t1_ms;
			busData[SystemGeneratorConstants::T2_ms] = bus._t2_ms;
			busData[SystemGeneratorConstants::T3_ms] = bus._t3_ms;
			busData[SystemGeneratorConstants::T4_ms] = bus._t4_ms;
			busData[SystemGeneratorConstants::T5_ms] = bus._t5_ms;
			busData[SystemGeneratorConstants::T6_ms] = bus._t6_ms;
			busData[SystemGeneratorConstants::T7_ms] = bus._t7_ms;
			// Always false, like in the old generator, even if the a2l names a seed and key
			// function. To be revised with the xcp refactoring.
			busData[SystemGeneratorConstants::UsesSeedAndKey] = false;
			for (size_t pollListIndex = 0; pollListIndex < bus._pollLists.size(); pollListIndex++)
			{
				json pollListData;
				pollListData[SystemGeneratorConstants::IntervalTime_ms] = bus._pollLists[pollListIndex]._intervalTime_ms;
				pollListData[SystemGeneratorConstants::Odts] = FirmwareGeneratorXcp::createOdtData(system, busIndex, pollListIndex, positions);
				busData[SystemGeneratorConstants::PollLists].push_back(pollListData);
			}
			result.push_back(busData);
		}
		return result;
	}

	json FirmwareGeneratorXcp::createIntervalData(const GeneratorSystem & system)
	{
		json result = json::array();
		for (const XcpTraceInterval & interval : system._xcpIntervals)
		{
			const XcpIntervalLayout layout(system, interval);
			json intervalData;
			intervalData[SystemGeneratorConstants::Frequency_Hz] = TemplateRenderer::numberToString(interval._frequency_Hz);
			intervalData[SystemGeneratorConstants::Id] = interval._id;
			intervalData[SystemGeneratorConstants::OdtDataSize] = layout._dataSize_byte;
			intervalData[SystemGeneratorConstants::Odts] = json::array();
			for (size_t odtIndex = 0; odtIndex < interval._odts.size(); odtIndex++)
			{
				const XcpBus & bus = system.xcpBus(interval._odts[odtIndex]);
				const XcpOdt & odt = system.xcpOdt(interval._odts[odtIndex]);
				json odtData;
				odtData[SystemGeneratorConstants::BusName] = bus._name;
				odtData[SystemGeneratorConstants::EcuAddress] = bus.odtAddress(odt);
				odtData[SystemGeneratorConstants::Offset] = layout._offsets.at(odtIndex);
				odtData[SystemGeneratorConstants::Size] = odt.size();
				intervalData[SystemGeneratorConstants::Odts].push_back(odtData);
			}
			result.push_back(intervalData);
		}
		return result;
	}

	json FirmwareGeneratorXcp::createOdtData(const GeneratorSystem & system, size_t busIndex, size_t pollListIndex,
		const map<OdtKey, OdtPosition> & positions)
	{
		const XcpBus & bus = system._xcpBusses.at(busIndex);
		const XcpPollList & pollList = bus._pollLists.at(pollListIndex);
		json result = json::array();
		for (size_t odtIndex = 0; odtIndex < pollList._odts.size(); odtIndex++)
		{
			const auto position = positions.find(OdtKey(busIndex, pollListIndex, odtIndex));
			if (position == positions.cend())
			{
				throw runtime_error("FirmwareGeneratorXcp::createOdtData: " + bus._name + ": odt " + to_string(odtIndex)
					+ " of poll list " + to_string(pollListIndex) + " is in no interval");
			}
			const XcpOdt & odt = pollList._odts[odtIndex];
			json odtData;
			odtData[SystemGeneratorConstants::EcuAddress] = bus.odtAddress(odt);
			odtData[SystemGeneratorConstants::Entries] = json::array();
			odtData[SystemGeneratorConstants::IntervalIndex] = position->second._intervalIndex;
			odtData[SystemGeneratorConstants::IntervalOffset] = position->second._offset;
			odtData[SystemGeneratorConstants::Size] = odt.size();
			for (const XcpOdtEntry & entry : odt._entries)
			{
				const XcpSignal & signal = bus._signals.at(entry._signalIndex);
				json entryData;
				entryData[SystemGeneratorConstants::SignalEcuAddress] = signal._ecuAddress;
				entryData[SystemGeneratorConstants::SignalName] = signal._name;
				entryData[SystemGeneratorConstants::SignalOffset] = entry._signalOffset;
				entryData[SystemGeneratorConstants::Size] = entry._size;
				odtData[SystemGeneratorConstants::Entries].push_back(entryData);
			}
			result.push_back(odtData);
		}
		return result;
	}

	map<FirmwareGeneratorXcp::OdtKey, FirmwareGeneratorXcp::OdtPosition> FirmwareGeneratorXcp::findOdtPositions(
		const GeneratorSystem & system)
	{
		map<OdtKey, OdtPosition> result;
		for (size_t intervalIndex = 0; intervalIndex < system._xcpIntervals.size(); intervalIndex++)
		{
			const XcpTraceInterval & interval = system._xcpIntervals[intervalIndex];
			const XcpIntervalLayout layout(system, interval);
			for (size_t odtIndex = 0; odtIndex < interval._odts.size(); odtIndex++)
			{
				const XcpOdtRef & odtRef = interval._odts[odtIndex];
				OdtPosition position;
				position._intervalIndex = intervalIndex;
				position._offset = layout._offsets.at(odtIndex);
				result.emplace(OdtKey(odtRef._busIndex, odtRef._pollListIndex, odtRef._odtIndex), position);
			}
		}
		return result;
	}
}
