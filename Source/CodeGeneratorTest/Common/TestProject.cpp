#include <CodeGeneratorTest/Common/TestProject.h>
#include <fstream>
#include <iterator>
#include <random>
#include <stdexcept>
#include <system_error>

using namespace CodeGenerator::Core::Workflow;
using namespace std;

namespace CodeGeneratorTest::Common
{
	TestProject::TestProject()
		: _folder()
	{
		// Tests may run at the same time, so every project needs its own folder.
		random_device random;
		this->_folder = filesystem::temp_directory_path() / ("CodeGeneratorTest_" + to_string(random()) + "_" + to_string(random()));
		filesystem::create_directories(this->_folder);
		filesystem::copy_file(CONFIG_SCHEMA_PATH, this->_folder / "ConfigSchema.json");
		TestProject::writeFile(this->configPath(), R"({
	"$schema": "../ConfigSchema.json",
	"ProjectInfos": {
		"Customer": "Test",
		"FirmwareVersion": "0.0.1",
		"FleetManagementRelease": "v0x",
		"Generation": 2,
		"ProjectName": "Artificial",
		"SystemName": "Artificial",
		"SystemVersion": "0.1"
	},
	"Debug": { "Frequency_Hz": 0.1, "IncludeVin": false },
	"Gps": { "Frequency_Hz": 0.5 },
	"Can": {
		"Busses": [
			{ "Hardware": 1, "Id": "Vehicle", "Type": "Standard", "BaudRate": 500e+3, "DbcNames": [ "Engine" ] }
		],
		"FrequencyMax_Hz": 10,
		"SelectionTable": "Signals"
	}
})");
		TestProject::writeFile(this->_folder / "Config" / "Engine.dbc",
			"VERSION \"\"\n\nNS_ :\n\nBS_:\n\nBU_: Ecu Tester\n\n"
			"BO_ 256 EngineData: 8 Ecu\n"
			" SG_ Speed : 0|16@1+ (0.125,0) [0|8031.875] \"rpm\" Tester\n"
			" SG_ Temperature : 16|8@1+ (1,-40) [-40|210] \"degC\" Tester\n");
		this->writeSignalList("Temperature");
	}

	TestProject::~TestProject()
	{
		// A folder that cannot be deleted is no reason to fail.
		error_code error;
		filesystem::remove_all(this->_folder, error);
	}

	filesystem::path TestProject::configPath() const
	{
		return this->_folder / "Config" / "Config.json";
	}

	GenerationSettings TestProject::createSettings() const
	{
		GenerationSettings result;
		result._configPath = this->configPath();
		return result;
	}

	const filesystem::path & TestProject::folder() const
	{
		return this->_folder;
	}

	string TestProject::readFile(const filesystem::path & filePath)
	{
		ifstream file(filePath, ios::binary);
		if (!file.is_open())
		{
			throw runtime_error("TestProject::readFile: " + filePath.string() + " cannot be read");
		}
		return string((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
	}

	void TestProject::selectMissingSignal() const
	{
		this->writeSignalList("NotInDbc");
	}

	string TestProject::signalToJson(const string & signalName)
	{
		return "{ \"signalName\": \"" + signalName + "\", \"sampleRateInHz\": 10,"
			" \"canDbc\": { \"name\": \"Engine\", \"baudRate\": 0, \"fileName\": \"Engine.dbc\" },"
			" \"canMessage\": { \"name\": \"EngineData\", \"frameId\": \"0x100\", \"byteSize\": 8 },"
			" \"choices\": null }";
	}

	void TestProject::writeFile(const filesystem::path & filePath, const string & text)
	{
		filesystem::create_directories(filePath.parent_path());
		ofstream file(filePath, ios::binary | ios::trunc);
		file << text;
		file.close();
		if (file.fail())
		{
			throw runtime_error("TestProject::writeFile: " + filePath.string() + " cannot be written");
		}
	}

	void TestProject::writeSignalList(const string & secondSignalName) const
	{
		TestProject::writeFile(this->_folder / "Config" / "Signals.json",
			"[" + TestProject::signalToJson("Speed") + ",\n" + TestProject::signalToJson(secondSignalName) + "]");
	}

}
