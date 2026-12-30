#pragma once

#include <CodeGenerator/Core/System/SystemBuilderXcp.h>
#include <stdexcept>
#include <string>

namespace CodeGenerator::Core::System
{
	template<typename TIfData>
	const TIfData & SystemBuilderXcp::findIfData(const VmmParser::A2l::Mcd::McdModule & module, const std::string & location)
	{
		const TIfData * result = nullptr;
		size_t count = 0;
		for (const VmmParser::A2l::Mcd::McdIfDataPtr & ifData : module._ifDatas)
		{
			const TIfData * candidate = dynamic_cast<const TIfData *>(ifData.get());
			if (candidate != nullptr)
			{
				result = candidate;
				count++;
			}
		}
		if (count != 1)
		{
			throw std::runtime_error("SystemBuilderXcp::findIfData: " + location + ": " + std::to_string(count)
				+ " IF_DATA " + TIfData::Name.toString() + " found, expected 1");
		}
		return *result;
	}
}
