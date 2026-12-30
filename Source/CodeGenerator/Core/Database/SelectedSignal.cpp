#include <CodeGenerator/Core/Database/SelectedSignal.h>

namespace CodeGenerator::Core::Database
{
	SelectedSignal::SelectedSignal()
		: _busName()
		, _displayName()
		, _frameId()
		, _frameName()
		, _hardwareId(0)
		, _sampleFrequency_Hz(0.0)
		, _signalName()
		, _signalType(SelectedSignalType::Unknown)
		, _vmmName()
		, _xcpPlus(false)
	{
	}

	void SelectedSignal::clear()
	{
		*this = SelectedSignal();
	}
}
