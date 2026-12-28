#include <OptiScan/Core/Generator/FirmwareGenerator.h>
#include <OptiScan/Core/Generator/FirmwareGeneratorCan.h>
#include <OptiScan/Core/Generator/FirmwareGeneratorLin.h>
#include <OptiScan/Core/Generator/FirmwareGeneratorXcp.h>
#include <OptiScan/Core/Generator/TemplateRenderer.h>
#include <OptiScan/Core/System/SystemConstants.h>

using namespace OptiScan::Core::Common;
using namespace OptiScan::Core::System;
using namespace nlohmann;
using namespace std;

namespace OptiScan::Core::Generator
{
	json FirmwareGenerator::createData(const GeneratorSystem & system, const Date & date)
	{
		json data;
		data["canBusLoadInterval"] = FirmwareGenerator::createIntervalData(system._canBusLoadInterval);
		data["canBusses"] = FirmwareGeneratorCan::createBusData(system);
		data["canIntervals"] = FirmwareGeneratorCan::createIntervalData(system);
		data["date"]["day"] = date._day;
		data["date"]["month"] = date._month;
		data["date"]["year"] = date._year;
		data["debugInterval"] = FirmwareGenerator::createIntervalData(system._debugInterval);
		data["dm1Interval"] = FirmwareGenerator::createIntervalData(system._dm1Interval);
		data["gpsInterval"] = FirmwareGenerator::createIntervalData(system._gpsInterval);
		data["gpsSources"]["altitude"] = FirmwareGenerator::createGpsSourceData(system._gpsSources._altitude);
		data["gpsSources"]["latitude"] = FirmwareGenerator::createGpsSourceData(system._gpsSources._latitude);
		data["gpsSources"]["longitude"] = FirmwareGenerator::createGpsSourceData(system._gpsSources._longitude);
		data["hasCanBusLoadInterval"] = system._hasCanBusLoadInterval;
		data["hasDm1Interval"] = system._hasDm1Interval;
		data["hasGpsSources"] = system._hasGpsSources;
		data["hasStandardTrace"] = system._standardTrace.has_value();
		data["linBusses"] = FirmwareGeneratorLin::createBusData(system);
		data["linIntervals"] = FirmwareGeneratorLin::createIntervalData(system);
		if (system._standardTrace.has_value())
		{
			data["standardTrace"]["interval"] = FirmwareGenerator::createIntervalData(system._standardTrace->_interval);
			data["standardTrace"]["version"] = FirmwareGenerator::createVersionData(system._standardTrace->_version);
		}
		data["systemName"] = system._projectInfo.systemNameWithGeneration();
		data["traceFileName"] = system._projectInfo.systemNameWithGeneration() + "Trace";
		data["version"] = FirmwareGenerator::createVersionData(system._projectInfo._systemVersion);
		data["xcpBusses"] = FirmwareGeneratorXcp::createBusData(system);
		data["xcpIntervals"] = FirmwareGeneratorXcp::createIntervalData(system);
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
				source["id"] = gpsSource._id;
				source["name"] = gpsSource._name;
				result.push_back(source);
			}
		}
		return result;
	}

	json FirmwareGenerator::createIntervalData(const TimedTraceInterval & interval)
	{
		json result;
		result["frequency_Hz"] = TemplateRenderer::numberToString(interval._frequency_Hz);
		result["id"] = interval._id;
		return result;
	}

	json FirmwareGenerator::createVersionData(const Version & version)
	{
		json result;
		result["major"] = version.getMajor();
		result["minor"] = version.getMinor();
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
