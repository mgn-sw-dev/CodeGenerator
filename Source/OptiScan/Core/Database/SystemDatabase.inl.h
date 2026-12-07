#pragma once

#include <OptiScan/Core/Database/SystemDatabase.h>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace OptiScan::Core::Database
{
	template<typename TFileName, typename TAssign>
	void SystemDatabase::assignSignals(SelectionTable & selectionTable, const std::string & tableName,
		TFileName fileName, TAssign assign)
	{
		std::map<std::string, std::vector<std::string>> unassigned;
		std::vector<SelectedSignal> assigned;
		assigned.reserve(selectionTable._selectedSignals.size());
		for (SelectedSignal & signal : selectionTable._selectedSignals)
		{
			if (assign(signal))
			{
				assigned.push_back(std::move(signal));
			}
			else
			{
				unassigned[fileName(signal)].push_back(signal._signalName);
			}
		}
		selectionTable._selectedSignals = std::move(assigned);

		for (const auto & [file, signalNames] : unassigned)
		{
			std::string message = tableName + " selection table: file '" + file + "' is not referenced by any bus in the config. "
				+ std::to_string(signalNames.size()) + " signal(s) will not be sampled:";
			for (const std::string & signalName : signalNames)
			{
				message += "\n\t- " + signalName;
			}
			this->logWarning(message);
		}
	}
}
