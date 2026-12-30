#include <CodeGenerator/Core/Generator/SpecificationConstants.h>
#include <CodeGenerator/Core/Generator/SpecificationGeneratorBase.h>
#include <CodeGenerator/Core/Generator/SystemGeneratorConstants.h>

using namespace CodeGenerator::Core::System;
using namespace nlohmann;
using namespace std;

namespace CodeGenerator::Core::Generator
{
	json SpecificationGeneratorBase::createBytestreamData(const TimedTraceInterval & interval, const string & name,
		const json & signals)
	{
		json result = SpecificationGeneratorBase::createIntervalData(interval, signals);
		result[SystemGeneratorConstants::IncludeOnlyValidData] = true;
		result[SystemGeneratorConstants::Name] = name;
		result[SystemGeneratorConstants::Type] = SpecificationConstants::Type::Bytestream;
		result[SystemGeneratorConstants::ValidFlagStyle] = SpecificationConstants::ValidFlagStyle::Bool8;
		return result;
	}

	json SpecificationGeneratorBase::createIntervalData(const TimedTraceInterval & interval, const json & signals)
	{
		json result;
		result[SystemGeneratorConstants::Frequency_Hz] = interval._frequency_Hz;
		result[SystemGeneratorConstants::Id] = interval._id;
		result[SystemGeneratorConstants::Signals] = signals;
		return result;
	}

	json SpecificationGeneratorBase::createSignalData(const string & name, const string & type)
	{
		json result;
		result[SystemGeneratorConstants::Name] = name;
		result[SystemGeneratorConstants::Type] = type;
		return result;
	}

	json SpecificationGeneratorBase::createSignalData(const string & name, const string & type, const string & unit)
	{
		json result = SpecificationGeneratorBase::createSignalData(name, type);
		result[SystemGeneratorConstants::Unit] = unit;
		return result;
	}

	json SpecificationGeneratorBase::createUnscaledSignalData(const string & name, const string & type, const string & unit)
	{
		json result = SpecificationGeneratorBase::createSignalData(name, type, unit);
		result[SystemGeneratorConstants::Offset] = 0;
		result[SystemGeneratorConstants::Scale] = 1;
		return result;
	}
}
