#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <algorithm>

using namespace std;

namespace CodeGenerator::Core::System
{
	GeneratorSystem::GeneratorSystem()
		: _bmiSensor()
		, _canBusLoadInterval()
		, _canBusses()
		, _canIntervals()
		, _debugInterval()
		, _dm1Interval()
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

	uint32_t GeneratorSystem::canHardwareIdMax() const
	{
		uint32_t result = 0;
		for (const CanBus & bus : this->_canBusses)
		{
			result = max<uint32_t>(result, bus._hardwareId);
		}
		return result;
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

	bool GeneratorSystem::hasBmiSensor() const
	{
		return this->_bmiSensor.has_value();
	}

	bool GeneratorSystem::hasCan() const
	{
		return !this->_canBusses.empty() && !this->_canIntervals.empty();
	}

	bool GeneratorSystem::hasCanBusLoad() const
	{
		return this->_hasCanBusLoadInterval;
	}

	bool GeneratorSystem::hasDm1() const
	{
		return this->_hasDm1Interval;
	}

	bool GeneratorSystem::hasLin() const
	{
		return !this->_linBusses.empty() && !this->_linIntervals.empty();
	}

	bool GeneratorSystem::hasStandardTrace() const
	{
		return this->_standardTrace.has_value();
	}

	bool GeneratorSystem::hasPressureSensor() const
	{
		return this->_pressureSensor.has_value();
	}

	bool GeneratorSystem::hasVoiceToCan() const
	{
		return this->_voiceToCan.has_value();
	}

	bool GeneratorSystem::hasXcp() const
	{
		return !this->_xcpBusses.empty() && !this->_xcpIntervals.empty();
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
		vector<const TraceFileInterval *> result = { &this->_debugInterval, &this->_gpsInterval };
		if (this->_hasCanBusLoadInterval)
		{
			result.push_back(&this->_canBusLoadInterval);
		}
		if (this->_hasDm1Interval)
		{
			result.push_back(&this->_dm1Interval);
		}
		if (this->_bmiSensor.has_value())
		{
			result.push_back(&this->_bmiSensor->_interval);
			result.push_back(&this->_bmiSensor->_temperatureInterval);
		}
		if (this->_pressureSensor.has_value())
		{
			result.push_back(&this->_pressureSensor->_interval);
		}
		for (const CanTraceInterval & interval : this->_canIntervals)
		{
			result.push_back(&interval);
		}
		for (const LinTraceInterval & interval : this->_linIntervals)
		{
			result.push_back(&interval);
		}
		for (const XcpTraceInterval & interval : this->_xcpIntervals)
		{
			result.push_back(&interval);
		}
		return result;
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
