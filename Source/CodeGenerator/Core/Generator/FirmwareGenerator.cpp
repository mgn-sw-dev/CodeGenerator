#include <CodeGenerator/Core/Generator/FirmwareGenerator.h>
#include <CodeGenerator/Core/Generator/FirmwareGeneratorCan.h>
#include <CodeGenerator/Core/Generator/FirmwareGeneratorLin.h>
#include <CodeGenerator/Core/Generator/FirmwareGeneratorXcp.h>
#include <CodeGenerator/Core/Generator/SystemGeneratorConstants.h>
#include <CodeGenerator/Core/Generator/TemplateRenderer.h>
#include <CodeGenerator/Core/System/SystemConstants.h>

using namespace CodeGenerator::Core::Common;
using namespace CodeGenerator::Core::System;
using namespace nlohmann;
using namespace std;

namespace CodeGenerator::Core::Generator
{
	json FirmwareGenerator::createData(const GeneratorSystem & system, const Date & date)
	{
		json data;
		if (system.hasCanBusLoad())
		{
			data[SystemGeneratorConstants::CanBusLoadInterval] = FirmwareGenerator::createIntervalData(*system._canBusLoadInterval);
		}
		data[SystemGeneratorConstants::CanBusses] = FirmwareGeneratorCan::createBusData(system);
		data[SystemGeneratorConstants::CanIntervals] = FirmwareGeneratorCan::createIntervalData(system);
		data[SystemGeneratorConstants::Date][SystemGeneratorConstants::Day] = date._day;
		data[SystemGeneratorConstants::Date][SystemGeneratorConstants::Month] = date._month;
		data[SystemGeneratorConstants::Date][SystemGeneratorConstants::Year] = date._year;
		data[SystemGeneratorConstants::DebugInterval] = FirmwareGenerator::createIntervalData(system._debugInterval);
		if (system.hasDm1())
		{
			data[SystemGeneratorConstants::Dm1Interval] = FirmwareGenerator::createIntervalData(*system._dm1Interval);
		}
		data[SystemGeneratorConstants::GpsInterval] = FirmwareGenerator::createIntervalData(system._gpsInterval);
		data[SystemGeneratorConstants::GpsSources] = FirmwareGenerator::createGpsSourceData(system._gpsSources);
		data[SystemGeneratorConstants::HasCanBusLoadInterval] = system.hasCanBusLoad();
		data[SystemGeneratorConstants::HasDm1Interval] = system.hasDm1();
		data[SystemGeneratorConstants::HasGpsSources] = system._hasGpsSources;
		data[SystemGeneratorConstants::HasStandardTrace] = system._standardTrace.has_value();
		data[SystemGeneratorConstants::LinBusses] = FirmwareGeneratorLin::createBusData(system);
		data[SystemGeneratorConstants::LinIntervals] = FirmwareGeneratorLin::createIntervalData(system);
		if (system._standardTrace.has_value())
		{
			json & standardTrace = data[SystemGeneratorConstants::StandardTrace];
			standardTrace[SystemGeneratorConstants::Interval] = FirmwareGenerator::createIntervalData(system._standardTrace->_interval);
			standardTrace[SystemGeneratorConstants::Version] = FirmwareGenerator::createVersionData(system._standardTrace->_version);
		}
		data[SystemGeneratorConstants::SystemName] = system._projectInfo.systemNameWithGeneration();
		data[SystemGeneratorConstants::TraceFileName] = system._projectInfo.traceFileName();
		data[SystemGeneratorConstants::Version] = FirmwareGenerator::createVersionData(system._projectInfo._systemVersion);
		data[SystemGeneratorConstants::XcpBusses] = FirmwareGeneratorXcp::createBusData(system);
		data[SystemGeneratorConstants::XcpIntervals] = FirmwareGeneratorXcp::createIntervalData(system);
		return data;
	}

	json FirmwareGenerator::createGpsSourceData(const vector<GpsSource> & gpsSources)
	{
		json result = json::array();
		for (const GpsSource & gpsSource : gpsSources)
		{
			if (gpsSource._id != SystemConstants::GpsSourceId::EstinoEdge)
			{
				json source;
				source[SystemGeneratorConstants::Id] = gpsSource._id;
				source[SystemGeneratorConstants::Name] = gpsSource._name;
				result.push_back(source);
			}
		}
		return result;
	}

	json FirmwareGenerator::createIntervalData(const TimedTraceInterval & interval)
	{
		json result;
		result[SystemGeneratorConstants::Frequency_Hz] = TemplateRenderer::numberToString(interval._frequency_Hz);
		result[SystemGeneratorConstants::Id] = interval._id;
		return result;
	}

	json FirmwareGenerator::createVersionData(const Version & version)
	{
		json result;
		result[SystemGeneratorConstants::Major] = version.getMajor();
		result[SystemGeneratorConstants::Minor] = version.getMinor();
		return result;
	}

	string FirmwareGenerator::fileName(const GeneratorSystem & system)
	{
		return system._projectInfo._systemName + FirmwareGenerator::FileName;
	}

	string FirmwareGenerator::generateContent(const GeneratorSystem & system, const Date & date)
	{
		return TemplateRenderer::render(FirmwareGenerator::TemplateName, FirmwareGenerator::createData(system, date));
	}
}
