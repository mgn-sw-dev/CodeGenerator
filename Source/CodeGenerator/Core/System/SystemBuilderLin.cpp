#include <CodeGenerator/Core/Database/VmmSignalCheck.h>
#include <CodeGenerator/Core/System/SystemBuilderLin.h>
#include <CodeGenerator/Core/System/SystemConstants.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <tuple>
#include <variant>

using namespace CodeGenerator::Core::Config;
using namespace CodeGenerator::Core::Database;
using namespace std;

namespace CodeGenerator::Core::System
{
	SystemBuilderLin::SystemBuilderLin()
		: SystemBuilderBase()
		, _intervalSignals()
	{
	}

	void SystemBuilderLin::addSelectedSignal(const SelectedSignal & selectedSignal, const vector<LinDatabase> & linDatabases,
		GeneratorSystem & system)
	{
		LinBus & bus = system._linBusses[SystemBuilderLin::findBusIndex(system._linBusses, selectedSignal._busName)];
		const string location = bus._name + ": " + selectedSignal._frameName + ": " + selectedSignal._signalName
			+ " (" + selectedSignal._vmmName + ")";
		const LinDatabase * linDatabase = VmmSignalCheck::findDatabase(linDatabases, selectedSignal._vmmName);
		const VmmParser::Ldf::LinFrame * ldfFrame = nullptr;
		if (linDatabase != nullptr)
		{
			const vector<VmmParser::Ldf::LinFrame> & ldfFrames = linDatabase->_ldfDatabase._frames;
			for (auto it = ldfFrames.cbegin(); ldfFrame == nullptr && it != ldfFrames.cend(); it++)
			{
				if (it->_name == selectedSignal._frameName)
				{
					ldfFrame = &(*it);
				}
			}
		}
		const VmmParser::Ldf::LinFrameSignal * ldfFrameSignal = nullptr;
		if (ldfFrame != nullptr)
		{
			for (auto it = ldfFrame->_signals.cbegin(); ldfFrameSignal == nullptr && it != ldfFrame->_signals.cend(); it++)
			{
				if (it->_name == selectedSignal._signalName)
				{
					ldfFrameSignal = &(*it);
				}
			}
		}
		const VmmParser::Ldf::LinSignal * ldfSignal = nullptr;
		if (ldfFrameSignal != nullptr)
		{
			const vector<VmmParser::Ldf::LinSignal> & ldfSignals = linDatabase->_ldfDatabase._signals;
			for (auto it = ldfSignals.cbegin(); ldfSignal == nullptr && it != ldfSignals.cend(); it++)
			{
				if (it->_name == selectedSignal._signalName)
				{
					ldfSignal = &(*it);
				}
			}
		}
		if (ldfSignal == nullptr)
		{
			throw runtime_error("SystemBuilderLin::addSelectedSignal: " + location + " not found");
		}

		const size_t frameIndex = SystemBuilderLin::findFrameIndex(bus, selectedSignal._frameName);
		if (frameIndex == bus._frames.size())
		{
			bus._frames.push_back(SystemBuilderLin::createFrame(*ldfFrame));
		}
		LinFrame & frame = bus._frames[frameIndex];
		if (SystemBuilderLin::findSignalIndex(frame, selectedSignal._signalName) != frame._signals.size())
		{
			throw runtime_error("SystemBuilderLin::addSelectedSignal: " + location + " is selected more than once");
		}
		frame._signals.push_back(SystemBuilderLin::createSignal(*ldfFrameSignal, *ldfSignal, linDatabase->_ldfDatabase,
			selectedSignal._displayName));

		IntervalSignal intervalSignal;
		intervalSignal._busName = bus._name;
		intervalSignal._frameName = selectedSignal._frameName;
		intervalSignal._frequency_Hz = selectedSignal._sampleFrequency_Hz;
		intervalSignal._signalName = selectedSignal._signalName;
		this->_intervalSignals.push_back(intervalSignal);
	}

	void SystemBuilderLin::build(const ConfigDatabase & configDatabase, const vector<LinDatabase> & linDatabases,
		const vector<SelectedSignal> & selectedSignals, GeneratorSystem & system)
	{
		this->_intervalSignals.clear();
		system._linBusses = SystemBuilderLin::createBusses(configDatabase, linDatabases);
		system._linIntervals.clear();
		for (const SelectedSignal & selectedSignal : selectedSignals)
		{
			if (selectedSignal._signalType == SelectedSignalType::Lin)
			{
				this->addSelectedSignal(selectedSignal, linDatabases, system);
			}
		}
		SystemBuilderLin::sortBusses(system);
		this->buildIntervals(system);
	}

	void SystemBuilderLin::buildIntervals(GeneratorSystem & system) const
	{
		for (const IntervalSignal & intervalSignal : this->_intervalSignals)
		{
			LinSignalRef signalRef;
			signalRef._busIndex = SystemBuilderLin::findBusIndex(system._linBusses, intervalSignal._busName);
			const LinBus & bus = system._linBusses[signalRef._busIndex];
			signalRef._frameIndex = SystemBuilderLin::findFrameIndex(bus, intervalSignal._frameName);
			signalRef._signalIndex = SystemBuilderLin::findSignalIndex(bus._frames[signalRef._frameIndex], intervalSignal._signalName);
			SystemBuilderBase::addSignalToInterval(system._linIntervals, signalRef, intervalSignal._frequency_Hz);
		}
		SystemBuilderBase::sortIntervalsByFrequency(system._linIntervals);
		SystemBuilderLin::sortIntervalSignals(system._linIntervals);
		SystemBuilderBase::assignIntervalIds(system._linIntervals, SystemConstants::IntervalId::LinMin,
			SystemConstants::IntervalId::LinMax, "lin");
	}

	vector<LinBus> SystemBuilderLin::createBusses(const ConfigDatabase & configDatabase, const vector<LinDatabase> & linDatabases)
	{
		vector<LinBus> result;
		if (configDatabase._linObject.has_value())
		{
			for (const LinBusObject & linBusObject : configDatabase._linObject->_busses)
			{
				const LinDatabase * linDatabase = VmmSignalCheck::findDatabase(linDatabases, linBusObject._ldfName);
				if (linDatabase == nullptr)
				{
					throw runtime_error("SystemBuilderLin::createBusses: ldf " + linBusObject._ldfName + " of lin bus "
						+ linBusObject._name + " is not loaded");
				}
				LinBus bus;
				bus._baudRate = static_cast<uint32_t>(lround(1000.0 * linDatabase->_ldfDatabase._speed_kBit_per_s));
				bus._hardwareId = linBusObject._hardwareId;
				bus._name = linBusObject._name;
				result.push_back(bus);
			}
		}
		return result;
	}

	LinFrame SystemBuilderLin::createFrame(const VmmParser::Ldf::LinFrame & ldfFrame)
	{
		LinFrame result;
		result._byteLength = ldfFrame._byteSize;
		result._id = ldfFrame._id;
		result._name = ldfFrame._name;
		return result;
	}

	LinSignal SystemBuilderLin::createSignal(const VmmParser::Ldf::LinFrameSignal & ldfFrameSignal,
		const VmmParser::Ldf::LinSignal & ldfSignal, const VmmParser::Ldf::LdfDatabase & ldfDatabase, const string & displayName)
	{
		LinSignal result;
		result._bitLength = ldfSignal._bitSize;
		result._displayName = displayName;
		result._name = ldfFrameSignal._name;
		result._startBit = ldfFrameSignal._offset;

		const VmmParser::Ldf::LinSignalRepresentation * representation = nullptr;
		for (auto it = ldfDatabase._signalRepresentations.cbegin();
			representation == nullptr && it != ldfDatabase._signalRepresentations.cend(); it++)
		{
			if (find(it->_signals.cbegin(), it->_signals.cend(), ldfSignal._name) != it->_signals.cend())
			{
				representation = &(*it);
			}
		}
		const VmmParser::Ldf::LinSignalEncodingType * encodingType = nullptr;
		if (representation != nullptr)
		{
			for (auto it = ldfDatabase._signalEncodingTypes.cbegin();
				encodingType == nullptr && it != ldfDatabase._signalEncodingTypes.cend(); it++)
			{
				if (it->_name == representation->_encodingType)
				{
					encodingType = &(*it);
				}
			}
		}
		if (encodingType != nullptr)
		{
			// Ascii and bcd values carry no information for the trace.
			for (const VmmParser::Ldf::LinValue & ldfValue : encodingType->_values)
			{
				const VmmParser::Ldf::LinLogicalValue * ldfLogical = get_if<VmmParser::Ldf::LinLogicalValue>(&ldfValue);
				const VmmParser::Ldf::LinPhysicalValue * ldfPhysical = get_if<VmmParser::Ldf::LinPhysicalValue>(&ldfValue);
				if (ldfLogical != nullptr)
				{
					LinLogicalValue value;
					value._text = ldfLogical->_textInfo;
					value._value = ldfLogical->_signalValue;
					result._values.push_back(value);
				}
				else if (ldfPhysical != nullptr)
				{
					LinPhysicalValue value;
					value._maximum = ldfPhysical->_maxValue;
					value._minimum = ldfPhysical->_minValue;
					value._offset = ldfPhysical->_offset;
					value._scale = ldfPhysical->_scale;
					value._unit = ldfPhysical->_textInfo;
					result._values.push_back(value);
				}
			}
		}
		return result;
	}

	size_t SystemBuilderLin::findBusIndex(const vector<LinBus> & busses, const string & busName)
	{
		size_t result = busses.size();
		for (size_t index = 0; result == busses.size() && index < busses.size(); index++)
		{
			if (busses[index]._name == busName)
			{
				result = index;
			}
		}
		if (result == busses.size())
		{
			throw runtime_error("SystemBuilderLin::findBusIndex: lin bus " + busName + " not found");
		}
		return result;
	}

	size_t SystemBuilderLin::findFrameIndex(const LinBus & bus, const string & frameName)
	{
		size_t result = bus._frames.size();
		for (size_t index = 0; result == bus._frames.size() && index < bus._frames.size(); index++)
		{
			if (bus._frames[index]._name == frameName)
			{
				result = index;
			}
		}
		return result;
	}

	size_t SystemBuilderLin::findSignalIndex(const LinFrame & frame, const string & signalName)
	{
		size_t result = frame._signals.size();
		for (size_t index = 0; result == frame._signals.size() && index < frame._signals.size(); index++)
		{
			if (frame._signals[index]._name == signalName)
			{
				result = index;
			}
		}
		return result;
	}

	void SystemBuilderLin::sortBusses(GeneratorSystem & system)
	{
		vector<LinBus> & busses = system._linBusses;
		busses.erase(remove_if(busses.begin(), busses.end(), [](const LinBus & bus)
		{
			return bus._frames.empty();
		}), busses.end());
		stable_sort(busses.begin(), busses.end(), [](const LinBus & a, const LinBus & b)
		{
			return a._hardwareId < b._hardwareId;
		});
		for (LinBus & bus : busses)
		{
			stable_sort(bus._frames.begin(), bus._frames.end(), [](const LinFrame & a, const LinFrame & b)
			{
				return a._id < b._id;
			});
			for (LinFrame & frame : bus._frames)
			{
				stable_sort(frame._signals.begin(), frame._signals.end(), [](const LinSignal & a, const LinSignal & b)
				{
					return a._startBit < b._startBit;
				});
			}
		}
	}

	void SystemBuilderLin::sortIntervalSignals(vector<LinTraceInterval> & intervals)
	{
		for (LinTraceInterval & interval : intervals)
		{
			stable_sort(interval._signals.begin(), interval._signals.end(), [](const LinSignalRef & a, const LinSignalRef & b)
			{
				return tie(a._busIndex, a._frameIndex, a._signalIndex) < tie(b._busIndex, b._frameIndex, b._signalIndex);
			});
		}
	}
}
