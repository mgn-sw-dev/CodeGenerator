#include <CodeGenerator/Core/Common/FileSystem.h>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <stdexcept>

using namespace std;
using namespace std::filesystem;

namespace CodeGenerator::Core::Common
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

	bool FileSystem::isUtf8(const string & text)
	{
		bool result = true;
		size_t index = 0;
		while (result && index < text.size())
		{
			const uint8_t lead = static_cast<uint8_t>(text[index]);
			size_t followingCount = 0;
			// Range of the second byte, excludes overlong encodings and surrogates.
			uint8_t secondMin = 0x80;
			uint8_t secondMax = 0xBF;
			if (0xC2 <= lead && lead <= 0xDF)
			{
				followingCount = 1;
			}
			else if (0xE0 <= lead && lead <= 0xEF)
			{
				followingCount = 2;
				if (lead == 0xE0)
				{
					secondMin = 0xA0;
				}
				else if (lead == 0xED)
				{
					secondMax = 0x9F;
				}
			}
			else if (0xF0 <= lead && lead <= 0xF4)
			{
				followingCount = 3;
				if (lead == 0xF0)
				{
					secondMin = 0x90;
				}
				else if (lead == 0xF4)
				{
					secondMax = 0x8F;
				}
			}
			else
			{
				result = lead < 0x80;
			}
			result = result && index + followingCount < text.size();
			for (size_t following = 1; result && following <= followingCount; following++)
			{
				const uint8_t value = static_cast<uint8_t>(text[index + following]);
				result = secondMin <= value && value <= secondMax;
				secondMin = 0x80;
				secondMax = 0xBF;
			}
			index += followingCount + 1;
		}
		return result;
	}

	string FileSystem::latin1ToUtf8(const string & text)
	{
		string result;
		result.reserve(text.size());
		for (const char character : text)
		{
			const uint8_t value = static_cast<uint8_t>(character);
			if (value < 0x80)
			{
				result += character;
			}
			else
			{
				result += static_cast<char>(0xC0 | (value >> 6));
				result += static_cast<char>(0x80 | (value & 0x3F));
			}
		}
		return result;
	}

	string FileSystem::readTextAsUtf8(const path & filePath)
	{
		ifstream file(filePath, ios::binary);
		if (!file.is_open())
		{
			throw runtime_error("FileSystem::readTextAsUtf8: File '" + filePath.string() + "' could not be opened.");
		}
		string result((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
		if (file.bad())
		{
			throw runtime_error("FileSystem::readTextAsUtf8: File '" + filePath.string() + "' could not be read.");
		}
		if (!FileSystem::isUtf8(result))
		{
			result = FileSystem::latin1ToUtf8(result);
		}
		return result;
	}
}
