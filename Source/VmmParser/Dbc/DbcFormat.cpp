
#include <VmmParser/Dbc/DbcFormat.h>

using namespace std;

namespace VmmParser::Dbc
{
	vector<DbcStringEscapeItem> const DbcFormat::StringEscapeItems =
	{
		{ '\\', '\\', false },
		{ '"', '"', false},
		// { 'n', '\n', true},
		// { 'r', '\r', true},
	};

	char const DbcFormat::StringEscapeStart('\\');

}
