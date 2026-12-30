#pragma once

#include <CodeGenerator/Core/Database/VmmSignalCheck.h>
#include <iomanip>
#include <sstream>

namespace CodeGenerator::Core::Database
{
	template<typename TValue>
	void VmmSignalCheck::addDifference(std::vector<std::string> & differences, const std::string & property,
		const TValue & usedValue, const TValue & otherValue)
	{
		if (usedValue != otherValue)
		{
			std::ostringstream text;
			text << std::boolalpha << std::setprecision(15) << property << ": " << usedValue << " / " << otherValue;
			differences.push_back(text.str());
		}
	}

	template<typename TDatabase>
	const TDatabase * VmmSignalCheck::findDatabase(const std::vector<TDatabase> & databases, const std::string & vmmName)
	{
		const TDatabase * result = nullptr;
		for (auto database = databases.cbegin(); result == nullptr && database != databases.cend(); database++)
		{
			if (database->_name == vmmName)
			{
				result = &(*database);
			}
		}
		return result;
	}
}
