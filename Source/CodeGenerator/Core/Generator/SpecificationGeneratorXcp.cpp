#include <CodeGenerator/Core/Generator/SpecificationConstants.h>
#include <CodeGenerator/Core/Generator/SpecificationGeneratorXcp.h>
#include <CodeGenerator/Core/Generator/SystemGeneratorConstants.h>
#include <stdexcept>
#include <variant>

using namespace CodeGenerator::Core::System;
using namespace nlohmann;
using namespace std;

namespace CodeGenerator::Core::Generator
{
	json SpecificationGeneratorXcp::createConversionData(const XcpConversion & conversion)
	{
		json result;
		result[SystemGeneratorConstants::Comment] = conversion._comment;
		if (holds_alternative<XcpLinearConversion>(conversion._formula))
		{
			const XcpLinearConversion & linear = get<XcpLinearConversion>(conversion._formula);
			json & linearData = result[SystemGeneratorConstants::Linear];
			linearData["A"] = linear._a;
			linearData["B"] = linear._b;
		}
		else if (holds_alternative<XcpRationalConversion>(conversion._formula))
		{
			const XcpRationalConversion & rational = get<XcpRationalConversion>(conversion._formula);
			json & rationalData = result[SystemGeneratorConstants::Rational];
			rationalData["A"] = rational._a;
			rationalData["B"] = rational._b;
			rationalData["C"] = rational._c;
			rationalData["D"] = rational._d;
			rationalData["E"] = rational._e;
			rationalData["F"] = rational._f;
		}
		else
		{
			result[SystemGeneratorConstants::TableVerb] = json::object();
		}
		return result;
	}

	json SpecificationGeneratorXcp::createIntervalData(const GeneratorSystem & system)
	{
		json result = json::array();
		for (const XcpTraceInterval & interval : system._xcpIntervals)
		{
			json intervalData;
			intervalData[SystemGeneratorConstants::Frequency_Hz] = interval._frequency_Hz;
			intervalData[SystemGeneratorConstants::Id] = interval._id;
			intervalData[SystemGeneratorConstants::Odts] = json::array();
			for (const XcpOdtRef & odtRef : interval._odts)
			{
				intervalData[SystemGeneratorConstants::Odts].push_back(
					SpecificationGeneratorXcp::createOdtData(system.xcpBus(odtRef), system.xcpOdt(odtRef)));
			}
			result.push_back(intervalData);
		}
		return result;
	}

	json SpecificationGeneratorXcp::createOdtData(const XcpBus & bus, const XcpOdt & odt)
	{
		json result;
		result[SystemGeneratorConstants::Bus] = bus._name;
		result[SystemGeneratorConstants::Entries] = json::array();
		result[SystemGeneratorConstants::Size] = odt.size();
		result[SystemGeneratorConstants::ValidFlagStyle] = SpecificationConstants::ValidFlagStyle::Bool8;
		uint32_t offset = 0;
		for (const XcpOdtEntry & entry : odt._entries)
		{
			json entryData;
			entryData[SystemGeneratorConstants::Offset] = offset;
			entryData[SystemGeneratorConstants::Signal] = SpecificationGeneratorXcp::createSignalData(
				bus._signals.at(entry._signalIndex));
			entryData[SystemGeneratorConstants::SignalOffset] = entry._signalOffset;
			entryData[SystemGeneratorConstants::Size] = entry._size;
			result[SystemGeneratorConstants::Entries].push_back(entryData);
			offset += entry._size;
		}
		return result;
	}

	json SpecificationGeneratorXcp::createSignalData(const XcpSignal & signal)
	{
		json result;
		result[SystemGeneratorConstants::Comment] = signal._comment;
		result[SystemGeneratorConstants::Conversion] = json::object();
		result[SystemGeneratorConstants::DataType] = SpecificationGeneratorXcp::dataTypeName(signal);
		result[SystemGeneratorConstants::EcuAddress] = signal._ecuAddress;
		result[SystemGeneratorConstants::LowerLimit] = signal._lowerLimit;
		result[SystemGeneratorConstants::Name] = signal._name;
		result[SystemGeneratorConstants::PhysicalUnit] = signal._physicalUnit;
		result[SystemGeneratorConstants::UpperLimit] = signal._upperLimit;
		if (signal._conversion.has_value())
		{
			result[SystemGeneratorConstants::Conversion] = SpecificationGeneratorXcp::createConversionData(*signal._conversion);
		}
		return result;
	}

	string SpecificationGeneratorXcp::dataTypeName(const XcpSignal & signal)
	{
		string result;
		switch (signal._dataType)
		{
		case XcpDataType::Float32:
			result = SpecificationConstants::Type::Float32;
			break;
		case XcpDataType::Int16:
			result = SpecificationConstants::Type::Int16;
			break;
		case XcpDataType::Int32:
			result = SpecificationConstants::Type::Int32;
			break;
		case XcpDataType::Int8:
			result = SpecificationConstants::Type::Int8;
			break;
		case XcpDataType::UInt16:
			result = SpecificationConstants::Type::UInt16;
			break;
		case XcpDataType::UInt32:
			result = SpecificationConstants::Type::UInt32;
			break;
		case XcpDataType::UInt8:
			result = SpecificationConstants::Type::UInt8;
			break;
		default:
			throw runtime_error("SpecificationGeneratorXcp::dataTypeName: " + signal._name + " has no data type");
		}
		if (signal._elementCount > 1)
		{
			result += "[" + to_string(signal._elementCount) + "]";
		}
		return result;
	}
}
