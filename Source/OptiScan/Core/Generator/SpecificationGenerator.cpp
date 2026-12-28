#include <OptiScan/Core/Generator/SpecificationConstants.h>
#include <OptiScan/Core/Generator/SpecificationGenerator.h>
#include <OptiScan/Core/Generator/SpecificationGeneratorCan.h>
#include <OptiScan/Core/Generator/SpecificationGeneratorLin.h>
#include <OptiScan/Core/Generator/SpecificationGeneratorXcp.h>
#include <OptiScan/Core/Generator/SystemGeneratorConstants.h>
#include <OptiScan/Core/Json/JsonWriter.h>
#include <OptiScan/Core/System/SystemConstants.h>
#include <algorithm>
#include <map>

using namespace OptiScan::Core::Common;
using namespace OptiScan::Core::Json;
using namespace OptiScan::Core::System;
using namespace nlohmann;
using namespace std;

namespace OptiScan::Core::Generator
{
	json SpecificationGenerator::createBusStatusData(const string & busName, uint32_t baudRate, const string & type,
		uint8_t hardwareId, const vector<string> & counterNames)
	{
		json hardware = SpecificationGenerator::createSignalData("HardwareId", SpecificationConstants::Type::UInt8);
		hardware[SystemGeneratorConstants::Value] = hardwareId;
		json result = SpecificationGenerator::createSignalData(busName + "Status", type);
		result[SystemGeneratorConstants::BaudRate] = baudRate;
		result[SystemGeneratorConstants::Entries] = json::array();
		result[SystemGeneratorConstants::Entries].push_back(hardware);
		for (const string & counterName : counterNames)
		{
			result[SystemGeneratorConstants::Entries].push_back(
				SpecificationGenerator::createSignalData(counterName, SpecificationConstants::Type::UInt32));
		}
		return result;
	}

	json SpecificationGenerator::createBytestreamData(const TimedTraceInterval & interval, const string & name,
		const json & signals)
	{
		json result = SpecificationGenerator::createIntervalData(interval, signals);
		result[SystemGeneratorConstants::IncludeOnlyValidData] = true;
		result[SystemGeneratorConstants::Name] = name;
		result[SystemGeneratorConstants::Type] = SpecificationConstants::Type::Bytestream;
		result[SystemGeneratorConstants::ValidFlagStyle] = SpecificationConstants::ValidFlagStyle::Bool8;
		return result;
	}

	json SpecificationGenerator::createCanBusLoadSignals(const GeneratorSystem & system)
	{
		map<uint32_t, string> busNames;
		uint32_t hardwareIdMax = 0;
		for (const CanBus & bus : system._canBusses)
		{
			busNames[bus._hardwareId] = bus._name;
			hardwareIdMax = max<uint32_t>(hardwareIdMax, bus._hardwareId);
		}
		json result = json::array();
		for (uint32_t hardwareId = 1; hardwareId <= hardwareIdMax; hardwareId++)
		{
			string name;
			const auto busName = busNames.find(hardwareId);
			if (busName != busNames.cend())
			{
				name = busName->second;
			}
			else
			{
				CanBus unusedBus;
				unusedBus._hardwareId = static_cast<uint8_t>(hardwareId);
				name = unusedBus.hardwareName();
			}
			json signal = SpecificationGenerator::createSignalData(name + "Load", SpecificationConstants::Type::UInt8, "%");
			signal[SystemGeneratorConstants::Offset] = 0;
			signal[SystemGeneratorConstants::Scale] = 1;
			result.push_back(signal);
		}
		return result;
	}

	json SpecificationGenerator::createData(const GeneratorSystem & system, const DateTime & time)
	{
		json data;
		data[SystemGeneratorConstants::DebugInterval] = SpecificationGenerator::createIntervalData(system._debugInterval,
			SpecificationGenerator::createDebugSignals(system));
		data[SystemGeneratorConstants::Filetype] = system._projectInfo.traceFileName();
		data[SystemGeneratorConstants::GenerationTime] = time.toString();
		data[SystemGeneratorConstants::GpsInterval] = SpecificationGenerator::createIntervalData(system._gpsInterval,
			SpecificationGenerator::createGpsSignals(system));
		data[SystemGeneratorConstants::Version] = system._projectInfo._systemVersion.toString();
		if (!system._canIntervals.empty())
		{
			data[SystemGeneratorConstants::CanIntervals] = SpecificationGeneratorCan::createIntervalData(system);
		}
		if (system._hasCanBusLoadInterval)
		{
			data[SystemGeneratorConstants::Intervals].push_back(SpecificationGenerator::createBytestreamData(
				system._canBusLoadInterval, "CanBusLoad", SpecificationGenerator::createCanBusLoadSignals(system)));
		}
		if (system._hasDm1Interval)
		{
			data[SystemGeneratorConstants::Intervals].push_back(SpecificationGenerator::createBytestreamData(
				system._dm1Interval, "FaultCodeDm1", SpecificationGenerator::createDm1Signals()));
		}
		if (!system._linIntervals.empty())
		{
			data[SystemGeneratorConstants::LinIntervals] = SpecificationGeneratorLin::createIntervalData(system);
		}
		if (!system._xcpIntervals.empty())
		{
			data[SystemGeneratorConstants::XcpCanIntervals] = SpecificationGeneratorXcp::createIntervalData(system);
		}
		return data;
	}

	json SpecificationGenerator::createDebugSignals(const GeneratorSystem & system)
	{
		json result = json::array();
		if (system._includeVin)
		{
			json vin = SpecificationGenerator::createSignalData("Vin", SpecificationConstants::Type::String16);
			vin[SystemGeneratorConstants::IsOptional] = true;
			result.push_back(SpecificationGenerator::createSignalData("VinIncluded", SpecificationConstants::Type::Bool8));
			result.push_back(vin);
		}
		for (const CanBus & bus : system._canBusses)
		{
			json busData = SpecificationGenerator::createBusStatusData(bus._name, bus._baudRate,
				SpecificationConstants::Type::CanBusStatus, bus._hardwareId,
				{ "ErrorCount", "LostCount", "MatchCount", "MessageCount" });
			busData[SystemGeneratorConstants::DataBaudRate] = nullptr;
			if (bus._dataBaudRate.has_value())
			{
				busData[SystemGeneratorConstants::DataBaudRate] = *bus._dataBaudRate;
			}
			busData[SystemGeneratorConstants::Entries].push_back(
				SpecificationGenerator::createSignalData("BusLoad", SpecificationConstants::Type::UInt8));
			result.push_back(busData);
		}
		for (const LinBus & bus : system._linBusses)
		{
			result.push_back(SpecificationGenerator::createBusStatusData(bus._name, bus._baudRate,
				SpecificationConstants::Type::LinBusStatus, bus._hardwareId,
				{ "ErrorCount", "HeaderCount", "InitCount", "MatchCount" }));
		}
		for (const XcpBus & bus : system._xcpBusses)
		{
			result.push_back(SpecificationGenerator::createBusStatusData(bus._name, bus._baudRate,
				SpecificationConstants::Type::XcpCanBusStatus, bus._hardwareId,
				{ "ErrorCount", "LostCount", "MatchCount", "MessageCount" }));
		}
		return result;
	}

	json SpecificationGenerator::createDm1Signals()
	{
		const uint32_t faultCodeCount = 16;
		const vector<string> controlUnitNames = { "ACM", "CPC", "MCM" };
		const vector<pair<string, string>> namesAndTypes =
		{
			{ "SPN", SpecificationConstants::Type::UInt32 },
			{ "FMI", SpecificationConstants::Type::UInt8 },
			{ "OC", SpecificationConstants::Type::UInt8 }
		};
		json result = json::array();
		for (const string & controlUnitName : controlUnitNames)
		{
			for (uint32_t index = 0; index < faultCodeCount; index++)
			{
				for (const auto & [name, type] : namesAndTypes)
				{
					json signal = SpecificationGenerator::createSignalData(
						controlUnitName + "_" + name + "_" + to_string(index), type);
					signal[SystemGeneratorConstants::Offset] = 0;
					signal[SystemGeneratorConstants::Scale] = 1;
					result.push_back(signal);
				}
			}
		}
		return result;
	}

	json SpecificationGenerator::createGpsSignals(const GeneratorSystem & system)
	{
		const string degree = "\xC2\xB0";
		const vector<pair<string, string>> namesAndUnits = { { "Latitude", degree }, { "Longitude", degree }, { "Altitude", "m" } };
		json choices = json::array();
		for (const GpsSource & gpsSource : system._gpsSources)
		{
			json choice;
			choice[SystemGeneratorConstants::Text] = gpsSource._name;
			choice[SystemGeneratorConstants::Value] = gpsSource._id;
			choices.push_back(choice);
		}
		json result = json::array();
		for (const auto & [name, unit] : namesAndUnits)
		{
			json source = SpecificationGenerator::createSignalData(name + "Source", SpecificationConstants::Type::UInt8);
			source[SystemGeneratorConstants::Choices] = choices;
			result.push_back(source);
			result.push_back(SpecificationGenerator::createSignalData(name, SpecificationConstants::Type::Float64, unit));
		}
		for (const auto & [name, unit] : namesAndUnits)
		{
			result.push_back(SpecificationGenerator::createSignalData(SystemConstants::GpsSourceNameEstinoEdge + name,
				SpecificationConstants::Type::Float64, unit));
		}
		return result;
	}

	json SpecificationGenerator::createIntervalData(const TimedTraceInterval & interval, const json & signals)
	{
		json result;
		result[SystemGeneratorConstants::Frequency_Hz] = interval._frequency_Hz;
		result[SystemGeneratorConstants::Id] = interval._id;
		result[SystemGeneratorConstants::Signals] = signals;
		return result;
	}

	json SpecificationGenerator::createSignalData(const string & name, const string & type)
	{
		json result;
		result[SystemGeneratorConstants::Name] = name;
		result[SystemGeneratorConstants::Type] = type;
		return result;
	}

	json SpecificationGenerator::createSignalData(const string & name, const string & type, const string & unit)
	{
		json result = SpecificationGenerator::createSignalData(name, type);
		result[SystemGeneratorConstants::Unit] = unit;
		return result;
	}

	string SpecificationGenerator::fileName(const GeneratorSystem & system, const Date & date)
	{
		return SpecificationGenerator::FileNamePrefix + system._projectInfo.systemNameWithGeneration() + "-"
			+ system._projectInfo._systemVersion.toString() + "-" + date.toString() + SpecificationGenerator::FileExtension;
	}

	string SpecificationGenerator::generateContent(const GeneratorSystem & system, const DateTime & time)
	{
		return JsonWriter::toString(SpecificationGenerator::createData(system, time));
	}
}
