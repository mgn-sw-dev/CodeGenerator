#include <CodeGenerator/Core/Workflow/OutputFolders.h>
#include <algorithm>
#include <stdexcept>
#include <vector>

using namespace std;

namespace CodeGenerator::Core::Workflow
{
	OutputFolders::OutputFolders(const GenerationSettings & settings)
		: _firmware()
		, _specification()
	{
		const filesystem::path configFolder = filesystem::absolute(settings._configPath).lexically_normal().parent_path();
		switch (settings._outputMode)
		{
		case OutputMode::Generated:
			this->_firmware = configFolder / OutputFolders::GeneratedFolder;
			this->_specification = this->_firmware;
			break;
		case OutputMode::Project:
			this->_firmware = OutputFolders::findFirmwareFolder(configFolder.parent_path());
			this->_specification = configFolder;
			break;
		case OutputMode::Custom:
			this->_firmware = settings._customFirmwarePath;
			this->_specification = settings._customSpecificationPath;
			break;
		}
	}

	filesystem::path OutputFolders::findFirmwareFolder(const filesystem::path & projectPath)
	{
		vector<filesystem::path> folders;
		for (const filesystem::directory_entry & entry : filesystem::directory_iterator(projectPath))
		{
			const filesystem::path folder = entry.path() / OutputFolders::SourceFolder / OutputFolders::GeneratedFolder;
			if (entry.path().filename().string().rfind(OutputFolders::FirmwareFolderPrefix, 0) == 0 && filesystem::is_directory(folder))
			{
				folders.push_back(folder);
			}
		}
		if (folders.size() != 1)
		{
			sort(folders.begin(), folders.end());
			string message = "OutputFolders::findFirmwareFolder: exactly one folder "
				+ (projectPath / (OutputFolders::FirmwareFolderPrefix + "*") / OutputFolders::SourceFolder / OutputFolders::GeneratedFolder).string()
				+ " is needed, found: " + to_string(folders.size());
			for (const filesystem::path & folder : folders)
			{
				message += "\n\t- " + folder.string();
			}
			throw runtime_error(message + "\nSet the output folders explicitly instead.");
		}
		return folders.front();
	}

}
