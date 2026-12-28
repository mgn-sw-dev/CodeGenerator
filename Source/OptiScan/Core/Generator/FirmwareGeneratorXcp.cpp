#include <OptiScan/Core/Generator/FirmwareGeneratorXcp.h>
#include <OptiScan/Core/Generator/IntervalLayout.h>
#include <OptiScan/Core/Generator/TemplateRenderer.h>
#include <stdexcept>
#include <string>

using namespace OptiScan::Core::System;
using namespace nlohmann;
using namespace std;

namespace OptiScan::Core::Generator
{
	json FirmwareGeneratorXcp::createBusData(const GeneratorSystem & system)
	{
		const map<OdtKey, OdtPosition> positions = FirmwareGeneratorXcp::findOdtPositions(system);
		json result = json::array();
		for (size_t busIndex = 0; busIndex < system._xcpBusses.size(); busIndex++)
		{
			const XcpBus & bus = system._xcpBusses[busIndex];
			json busData;
			busData["baudRate"] = bus._baudRate;
			busData["hardware"] = bus.hardwareName();
			busData["masterCanId"] = bus._masterCanId;
			busData["name"] = bus._name;
			busData["pollLists"] = json::array();
			busData["slaveCanId"] = bus._slaveCanId;
			busData["t1_ms"] = bus._t1_ms;
			busData["t2_ms"] = bus._t2_ms;
			busData["t3_ms"] = bus._t3_ms;
			busData["t4_ms"] = bus._t4_ms;
			busData["t5_ms"] = bus._t5_ms;
			busData["t6_ms"] = bus._t6_ms;
			busData["t7_ms"] = bus._t7_ms;
			// Always false, like in the old generator, even if the a2l names a seed and key
			// function. To be revised with the xcp refactoring.
			busData["usesSeedAndKey"] = false;
			for (size_t pollListIndex = 0; pollListIndex < bus._pollLists.size(); pollListIndex++)
			{
				json pollListData;
				pollListData["intervalTime_ms"] = bus._pollLists[pollListIndex]._intervalTime_ms;
				pollListData["odts"] = FirmwareGeneratorXcp::createOdtData(system, busIndex, pollListIndex, positions);
				busData["pollLists"].push_back(pollListData);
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
			intervalData["frequency_Hz"] = TemplateRenderer::numberToString(interval._frequency_Hz);
			intervalData["id"] = interval._id;
			intervalData["odtDataSize"] = layout._dataSize_byte;
			intervalData["odts"] = json::array();
			for (size_t odtIndex = 0; odtIndex < interval._odts.size(); odtIndex++)
			{
				const XcpBus & bus = system.xcpBus(interval._odts[odtIndex]);
				const XcpOdt & odt = system.xcpOdt(interval._odts[odtIndex]);
				json odtData;
				odtData["busName"] = bus._name;
				odtData["ecuAddress"] = bus.odtAddress(odt);
				odtData["offset"] = layout._offsets.at(odtIndex);
				odtData["size"] = odt.size();
				intervalData["odts"].push_back(odtData);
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
			odtData["ecuAddress"] = bus.odtAddress(odt);
			odtData["entries"] = json::array();
			odtData["intervalIndex"] = position->second._intervalIndex;
			odtData["intervalOffset"] = position->second._offset;
			odtData["size"] = odt.size();
			for (const XcpOdtEntry & entry : odt._entries)
			{
				const XcpSignal & signal = bus._signals.at(entry._signalIndex);
				json entryData;
				entryData["signalEcuAddress"] = signal._ecuAddress;
				entryData["signalName"] = signal._name;
				entryData["signalOffset"] = entry._signalOffset;
				entryData["size"] = entry._size;
				odtData["entries"].push_back(entryData);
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
