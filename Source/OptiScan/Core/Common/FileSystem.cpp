#include <OptiScan/Core/Common/FileSystem.h>

using namespace std;
using namespace std::filesystem;

namespace OptiScan::Core::Common
{
	bool FileSystem::existsCaseSensitive(const path & filePath)
	{
		bool isFound = false;
		if (is_regular_file(filePath))
		{
			path directory = current_path();
			if (filePath.has_parent_path())
			{
				directory = filePath.parent_path();
			}
			const path fileName = filePath.filename();
			for (directory_iterator entry(directory); !isFound && entry != directory_iterator(); entry++)
			{
				isFound = (entry->path().filename().native() == fileName.native());
			}
		}
		return isFound;
	}

	bool FileSystem::existsNoCase(const path & filePath)
	{
		bool isFound = false;
		if (is_regular_file(filePath))
		{
			isFound = exists(filePath);
		}
		return isFound;
	}
}
