#include <CodeGenerator/Core/Generator/SpecificationConstants.h>
#include <CodeGenerator/Core/Generator/SpecificationGeneratorLin.h>
#include <CodeGenerator/Core/Generator/SystemGeneratorConstants.h>
#include <CodeGenerator/Core/System/IntervalLayout.h>
#include <variant>

using namespace CodeGenerator::Core::System;
using namespace nlohmann;
using namespace std;

namespace CodeGenerator::Core::Generator
{
	json SpecificationGeneratorLin::createFrameData(const LinBus & bus, const LinFrame & frame)
	{
		json result;
		result[SystemGeneratorConstants::Bus] = bus._name;
		result[SystemGeneratorConstants::ByteLength] = frame._byteLength;
		result[SystemGeneratorConstants::Id] = frame._id;
		result[SystemGeneratorConstants::Name] = frame._name;
		result[SystemGeneratorConstants::SelectedSignals] = json::array();
		result[SystemGeneratorConstants::ValidFlagStyle] = SpecificationConstants::ValidFlagStyle::Bool8;
		for (const LinSignal & signal : frame._signals)
		{
			result[SystemGeneratorConstants::SelectedSignals].push_back(SpecificationGeneratorLin::createSignalData(signal));
		}
		return result;
	}

	json SpecificationGeneratorLin::createIntervalData(const GeneratorSystem & system)
	{
		json result = json::array();
		for (const LinTraceInterval & interval : system._linIntervals)
		{
			const LinIntervalLayout layout(system, interval);
			json intervalData;
			intervalData[SystemGeneratorConstants::Frames] = json::array();
			intervalData[SystemGeneratorConstants::Frequency_Hz] = interval._frequency_Hz;
			intervalData[SystemGeneratorConstants::Id] = interval._id;
			for (const LinIntervalFrame & intervalFrame : layout._frames)
			{
				const LinBus & bus = system._linBusses.at(intervalFrame._busIndex);
				intervalData[SystemGeneratorConstants::Frames].push_back(
					SpecificationGeneratorLin::createFrameData(bus, bus._frames.at(intervalFrame._frameIndex)));
			}
			result.push_back(intervalData);
		}
		return result;
	}

	json SpecificationGeneratorLin::createSignalData(const LinSignal & signal)
	{
		json result;
		result[SystemGeneratorConstants::BitLength] = signal._bitLength;
		result[SystemGeneratorConstants::Name] = signal._displayName;
		result[SystemGeneratorConstants::StartBit] = signal._startBit;
		result[SystemGeneratorConstants::Values] = json::array();
		for (const LinSignalValue & value : signal._values)
		{
			json valueData;
			if (holds_alternative<LinLogicalValue>(value))
			{
				const LinLogicalValue & logical = get<LinLogicalValue>(value);
				valueData[SystemGeneratorConstants::Text] = logical._text;
				valueData[SystemGeneratorConstants::Type] = SpecificationConstants::Type::Logical;
				valueData[SystemGeneratorConstants::Value] = logical._value;
			}
			else
			{
				const LinPhysicalValue & physical = get<LinPhysicalValue>(value);
				valueData[SystemGeneratorConstants::Maximum] = physical._maximum;
				valueData[SystemGeneratorConstants::Minimum] = physical._minimum;
				valueData[SystemGeneratorConstants::Offset] = physical._offset;
				valueData[SystemGeneratorConstants::Scale] = physical._scale;
				valueData[SystemGeneratorConstants::Type] = SpecificationConstants::Type::Physical;
				valueData[SystemGeneratorConstants::Unit] = physical._unit;
			}
			result[SystemGeneratorConstants::Values].push_back(valueData);
		}
		return result;
	}
}
