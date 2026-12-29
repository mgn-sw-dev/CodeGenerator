#include <OptiScan/Core/System/GeneratorSystem.h>
#include <OptiScan/Core/System/SystemConstants.h>

using namespace std;

namespace OptiScan::Core::System
{
	GeneratorSystem::GeneratorSystem()
		: _bmiSensor()
		, _canBusLoadInterval(SystemConstants::IntervalId::CanBusLoad)
		, _canBusses()
		, _canIntervals()
		, _debugInterval()
		, _dm1Interval(SystemConstants::IntervalId::Dm1)
		, _gpsInterval()
		, _gpsSources()
		, _hasCanBusLoadInterval(false)
		, _hasDm1Interval(false)
		, _hasGpsSources(false)
		, _linBusses()
		, _linIntervals()
		, _pressureSensor()
		, _projectInfo()
		, _standardTrace()
		, _voiceToCan()
		, _xcpBusses()
		, _xcpIntervals()
	{
	}

	const CanBus & GeneratorSystem::canBus(const CanSignalRef & signalRef) const
	{
		return this->_canBusses.at(signalRef._busIndex);
	}

	const CanMessage & GeneratorSystem::canMessage(const CanSignalRef & signalRef) const
	{
		return this->canBus(signalRef)._messages.at(signalRef._messageIndex);
	}

	const CanSignal & GeneratorSystem::canSignal(const CanSignalRef & signalRef) const
	{
		return this->canMessage(signalRef)._signals.at(signalRef._signalIndex);
	}

	void GeneratorSystem::clear()
	{
		*this = GeneratorSystem();
	}

	const LinBus & GeneratorSystem::linBus(const LinSignalRef & signalRef) const
	{
		return this->_linBusses.at(signalRef._busIndex);
	}

	const LinFrame & GeneratorSystem::linFrame(const LinSignalRef & signalRef) const
	{
		return this->linBus(signalRef)._frames.at(signalRef._frameIndex);
	}

	const LinSignal & GeneratorSystem::linSignal(const LinSignalRef & signalRef) const
	{
		return this->linFrame(signalRef)._signals.at(signalRef._signalIndex);
	}

	vector<const TraceFileInterval *> GeneratorSystem::traceFileIntervals() const
	{
		return { &this->_debugInterval, &this->_gpsInterval };
	}

	const XcpBus & GeneratorSystem::xcpBus(const XcpOdtRef & odtRef) const
	{
		return this->_xcpBusses.at(odtRef._busIndex);
	}

	const XcpOdt & GeneratorSystem::xcpOdt(const XcpOdtRef & odtRef) const
	{
		return this->xcpPollList(odtRef)._odts.at(odtRef._odtIndex);
	}

	const XcpPollList & GeneratorSystem::xcpPollList(const XcpOdtRef & odtRef) const
	{
		return this->xcpBus(odtRef)._pollLists.at(odtRef._pollListIndex);
	}
}
