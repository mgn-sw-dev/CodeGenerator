#pragma once

#include <OptiScan/Core/Database/VmmSignalCheck.h>

namespace OptiScan::Core::Database
{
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
