#include <OptiScan/Core/Generator/FirmwareGeneratorLin.h>
#include <OptiScan/Core/Generator/IntervalLayout.h>
#include <OptiScan/Core/Generator/TemplateRenderer.h>

using namespace OptiScan::Core::System;
using namespace nlohmann;
using namespace std;

namespace OptiScan::Core::Generator
{
	json FirmwareGeneratorLin::createBusData(const GeneratorSystem & system)
	{
		json result = json::array();
		for (const LinBus & bus : system._linBusses)
		{
			json busData;
			busData["baudRate"] = bus._baudRate;
			busData["hardware"] = bus.hardwareName();
			busData["name"] = bus._name;
			result.push_back(busData);
		}
		return result;
	}

	json FirmwareGeneratorLin::createIntervalData(const GeneratorSystem & system)
	{
		json result = json::array();
		for (const LinTraceInterval & interval : system._linIntervals)
		{
			const LinIntervalLayout layout(system, interval);
			json intervalData;
			intervalData["frameDataSize"] = layout._dataSize_byte;
			intervalData["frames"] = json::array();
			intervalData["frequency_Hz"] = TemplateRenderer::numberToString(interval._frequency_Hz);
			intervalData["id"] = interval._id;
			for (const LinIntervalFrame & intervalFrame : layout._frames)
			{
				const LinBus & bus = system._linBusses.at(intervalFrame._busIndex);
				const LinFrame & frame = bus._frames.at(intervalFrame._frameIndex);
				json frameData;
				frameData["busName"] = bus._name;
				frameData["byteLength"] = frame._byteLength;
				frameData["id"] = frame._id;
				frameData["name"] = frame._name;
				frameData["offset"] = intervalFrame._offset;
				intervalData["frames"].push_back(frameData);
			}
			result.push_back(intervalData);
		}
		return result;
	}
}
