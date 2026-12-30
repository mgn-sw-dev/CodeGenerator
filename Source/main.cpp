#include <CodeGenerator/View/Console/ConsoleApplication.h>
#include <string>
#include <vector>

using namespace CodeGenerator::View::Console;

int main(int argc, char * argv[])
{
	std::vector<std::string> arguments;
	// The first argument is the name of the program.
	for (int i = 1; i < argc; i++)
	{
		arguments.emplace_back(argv[i]);
	}
	ConsoleApplication application;
	return application.run(arguments);
}
