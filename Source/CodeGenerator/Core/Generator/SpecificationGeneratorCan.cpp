#include <CodeGenerator/Core/Generator/SpecificationConstants.h>
#include <CodeGenerator/Core/Generator/SpecificationGeneratorCan.h>
#include <CodeGenerator/Core/Generator/SystemGeneratorConstants.h>

using namespace CodeGenerator::Core::System;
using namespace nlohmann;
using namespace std;

namespace CodeGenerator::Core::Generator
{
	json SpecificationGeneratorCan::createIntervalData(const GeneratorSystem & system)
	{
		json result = json::array();
		for (const CanTraceInterval & interval : system._canIntervals)
		{
			json intervalData;
			intervalData[SystemGeneratorConstants::Frequency_Hz] = interval._frequency_Hz;
			intervalData[SystemGeneratorConstants::Id] = interval._id;
			intervalData[SystemGeneratorConstants::IncludeOnlyValidData] = interval._includeOnlyValidData;
			intervalData[SystemGeneratorConstants::Signals] = json::array();
			for (const CanSignalRef & signalRef : interval._signals)
			{
				intervalData[SystemGeneratorConstants::Signals].push_back(
					SpecificationGeneratorCan::createSignalData(system, signalRef));
			}
			result.push_back(intervalData);
		}
		return result;
	}

	json SpecificationGeneratorCan::createSignalData(const GeneratorSystem & system, const CanSignalRef & signalRef)
	{
		const CanMessage & message = system.canMessage(signalRef);
		const CanSignal & signal = system.canSignal(signalRef);
		json result;
		result[SystemGeneratorConstants::BitLength] = signal._bitLength;
		result[SystemGeneratorConstants::Bus] = system.canBus(signalRef)._name;
		result[SystemGeneratorConstants::Choices] = json::array();
		result[SystemGeneratorConstants::Comment] = signal._comment;
		result[SystemGeneratorConstants::IsMultiplexor] = message._multiplexorIndex == signalRef._signalIndex;
		result[SystemGeneratorConstants::Maximum] = signal._maximum;
		result[SystemGeneratorConstants::Message] = message._name;
		result[SystemGeneratorConstants::Minimum] = signal._minimum;
		result[SystemGeneratorConstants::MultiplexorSwitchValue] = nullptr;
		result[SystemGeneratorConstants::Name] = signal._displayName;
		result[SystemGeneratorConstants::Offset] = signal._offset;
		result[SystemGeneratorConstants::Scale] = signal._factor;
		result[SystemGeneratorConstants::Unit] = signal._unit;
		result[SystemGeneratorConstants::ValidFlagStyle] = SpecificationConstants::ValidFlagStyle::Bool1;
		result[SystemGeneratorConstants::ValueType] = SpecificationConstants::Type::Unsigned;
		if (signal._isSigned)
		{
			result[SystemGeneratorConstants::ValueType] = SpecificationConstants::Type::Signed;
		}
		if (signal._multiplexorSwitchValue.has_value())
		{
			result[SystemGeneratorConstants::MultiplexorSwitchValue] = *signal._multiplexorSwitchValue;
		}
		for (const CanValueDescription & valueDescription : signal._valueDescriptions)
		{
			json choice;
			choice[SystemGeneratorConstants::Description] = valueDescription._description;
			choice[SystemGeneratorConstants::Value] = valueDescription._value;
			result[SystemGeneratorConstants::Choices].push_back(choice);
		}
		return result;
	}
}
