#pragma once

#include <VmmParser/A2l/Mcd/McdIdent.h>
#include <string>

namespace VmmParser::A2l::Mcd
{
	struct McdHeader
	{
		std::string _comment;
		McdIdent _projectNo;
		std::string _version;
	};

}
