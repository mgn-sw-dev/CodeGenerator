
#include <CodeGenerator/Core/Config/ConfigDatabaseLin.h>

namespace CodeGenerator::Core::Config
{
	void LinBusObject::clear()
	{
		this->BusObject::clear();
		this->_ldfName.clear();
	}

}
