#include <CodeGenerator/Core/Generator/FirmwareGeneratorLin.h>
#include <CodeGenerator/Core/Generator/SystemGeneratorConstants.h>
#include <CodeGenerator/Core/Generator/TemplateRenderer.h>
#include <CodeGenerator/Core/System/IntervalLayout.h>

using namespace CodeGenerator::Core::System;
using namespace nlohmann;
using namespace std;

namespace CodeGenerator::Core::Generator
{
	json FirmwareGeneratorLin::createBusData(const GeneratorSystem & system)
	{
		json result = json::array();
		for (const LinBus & bus : system._linBusses)
		{
			json busData;
			busData[SystemGeneratorConstants::BaudRate] = bus._baudRate;
			busData[SystemGeneratorConstants::Hardware] = bus.hardwareName();
			busData[SystemGeneratorConstants::Name] = bus._name;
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
			intervalData[SystemGeneratorConstants::FrameDataSize] = layout._dataSize_byte;
			intervalData[SystemGeneratorConstants::Frames] = json::array();
			intervalData[SystemGeneratorConstants::Frequency_Hz] = TemplateRenderer::numberToString(interval._frequency_Hz);
			intervalData[SystemGeneratorConstants::Id] = interval._id;
			for (const LinIntervalFrame & intervalFrame : layout._frames)
			{
				const LinBus & bus = system._linBusses.at(intervalFrame._busIndex);
				const LinFrame & frame = bus._frames.at(intervalFrame._frameIndex);
				json frameData;
				frameData[SystemGeneratorConstants::BusName] = bus._name;
				frameData[SystemGeneratorConstants::ByteLength] = frame._byteLength;
				frameData[SystemGeneratorConstants::Id] = frame._id;
				frameData[SystemGeneratorConstants::Name] = frame._name;
				frameData[SystemGeneratorConstants::Offset] = intervalFrame._offset;
				intervalData[SystemGeneratorConstants::Frames].push_back(frameData);
			}
			result.push_back(intervalData);
		}
		return result;
	}
}
