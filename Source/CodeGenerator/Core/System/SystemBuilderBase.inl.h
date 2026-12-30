#pragma once

#include <CodeGenerator/Core/System/SystemBuilderBase.h>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

namespace CodeGenerator::Core::System
{
	template<typename TInterval, typename TSignalRef>
	void SystemBuilderBase::addSignalToInterval(std::vector<TInterval> & intervals, const TSignalRef & signalRef, double frequency_Hz)
	{
		SystemBuilderBase::findOrCreateInterval(intervals, frequency_Hz)._signals.push_back(signalRef);
	}

	template<typename TInterval>
	void SystemBuilderBase::assignIntervalIds(std::vector<TInterval> & intervals, uint8_t minimumId, uint8_t maximumId,
		const std::string & intervalType)
	{
		const size_t idCount = static_cast<size_t>(maximumId) - minimumId + 1;
		if (intervals.size() > idCount)
		{
			throw std::runtime_error("SystemBuilderBase::assignIntervalIds: " + std::to_string(intervals.size()) + " "
				+ intervalType + " intervals, but only " + std::to_string(idCount) + " ids ("
				+ std::to_string(minimumId) + " - " + std::to_string(maximumId) + ") available");
		}
		for (size_t index = 0; index < intervals.size(); index++)
		{
			intervals[index]._id = static_cast<uint8_t>(minimumId + index);
		}
	}

	template<typename TInterval>
	TInterval & SystemBuilderBase::findOrCreateInterval(std::vector<TInterval> & intervals, double frequency_Hz)
	{
		if (!(frequency_Hz > 0.0))
		{
			throw std::runtime_error("SystemBuilderBase::findOrCreateInterval: sample frequency "
				+ std::to_string(frequency_Hz) + " Hz is not greater than 0 Hz");
		}
		auto interval = std::find_if(intervals.begin(), intervals.end(),
			[frequency_Hz](const TInterval & candidate)
			{
				return candidate._frequency_Hz == frequency_Hz;
			});
		if (interval == intervals.end())
		{
			TInterval newInterval;
			newInterval._frequency_Hz = frequency_Hz;
			intervals.push_back(newInterval);
			interval = intervals.end() - 1;
		}
		return *interval;
	}

	template<typename TInterval>
	void SystemBuilderBase::sortIntervalsByFrequency(std::vector<TInterval> & intervals)
	{
		std::stable_sort(intervals.begin(), intervals.end(), [](const TInterval & a, const TInterval & b)
		{
			return a._frequency_Hz > b._frequency_Hz;
		});
	}
}
