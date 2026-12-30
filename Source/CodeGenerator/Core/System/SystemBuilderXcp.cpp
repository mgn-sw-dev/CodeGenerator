#include <CodeGenerator/Core/Database/VmmSignalCheck.h>
#include <CodeGenerator/Core/System/SystemBuilderXcp.h>
#include <CodeGenerator/Core/System/SystemConstants.h>
#include <VmmParser/A2l/IfData/Xcp/XcpIfData.h>
#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>
#include <utility>

using namespace CodeGenerator::Core::Config;
using namespace CodeGenerator::Core::Database;
using namespace CodeGenerator::Core::Log;
using namespace VmmParser::A2l::IfData::Xcp;
using namespace VmmParser::A2l::Mcd;
using namespace std;

namespace CodeGenerator::Core::System
{
	SystemBuilderXcp::SystemBuilderXcp()
		: SystemBuilderBase()
		, _cappedSignalCount(0)
		, _intervalOdts()
	{
	}

	void SystemBuilderXcp::build(const ConfigDatabase & configDatabase, const vector<XcpDatabase> & xcpDatabases,
		const vector<SelectedSignal> & selectedSignals, GeneratorSystem & system)
	{
		this->_cappedSignalCount = 0;
		this->_intervalOdts.clear();
		system._xcpBusses.clear();
		system._xcpIntervals.clear();
		optional<double> frequencyMax_Hz;
		if (configDatabase._canObject.has_value())
		{
			frequencyMax_Hz = configDatabase._canObject->_xcpFrequencyMax_Hz;
			for (const CanBusObject & busObject : configDatabase._canObject->_busses)
			{
				vector<const SelectedSignal *> busSignals;
				if (busObject._type == CanBusType::Xcp || busObject._type == CanBusType::XcpPlus)
				{
					for (const SelectedSignal & selectedSignal : selectedSignals)
					{
						if (selectedSignal._signalType == SelectedSignalType::Xcp && selectedSignal._busName == busObject._name)
						{
							busSignals.push_back(&selectedSignal);
						}
					}
				}
				if (!busSignals.empty())
				{
					const XcpDatabase * xcpDatabase = VmmSignalCheck::findDatabase(xcpDatabases, busObject._a2lName);
					if (xcpDatabase == nullptr)
					{
						throw runtime_error("SystemBuilderXcp::build: a2l " + busObject._a2lName + " of xcp bus "
							+ busObject._name + " is not loaded");
					}
					system._xcpBusses.push_back(this->buildBus(busObject, *xcpDatabase, busSignals, frequencyMax_Hz));
				}
			}
		}
		// Every selected signal must belong to one of the busses built above.
		for (const SelectedSignal & selectedSignal : selectedSignals)
		{
			if (selectedSignal._signalType == SelectedSignalType::Xcp)
			{
				SystemBuilderXcp::findBusIndex(system._xcpBusses, selectedSignal._busName);
			}
		}
		stable_sort(system._xcpBusses.begin(), system._xcpBusses.end(), [](const XcpBus & a, const XcpBus & b)
		{
			return a._hardwareId < b._hardwareId;
		});
		this->buildIntervals(frequencyMax_Hz, system);
	}

	XcpBus SystemBuilderXcp::buildBus(const CanBusObject & busObject, const XcpDatabase & xcpDatabase,
		const vector<const SelectedSignal *> & selectedSignals, const optional<double> & frequencyMax_Hz)
	{
		const vector<McdModule> & modules = xcpDatabase._a2lDatabase._project._modules;
		if (modules.size() != 1)
		{
			throw runtime_error("SystemBuilderXcp::buildBus: " + busObject._name + ": a2l " + xcpDatabase._name + " has "
				+ to_string(modules.size()) + " modules, expected 1");
		}
		const McdModule & module = modules.front();
		XcpBus result;
		SystemBuilderXcp::initializeBus(result, busObject, module);

		// An a2l holds thousands of measurements, so they are indexed by name once.
		map<string, const McdMeasurement *> measurements;
		for (const McdMeasurement & measurement : module._measurements)
		{
			measurements.emplace(measurement._name.toString(), &measurement);
		}

		vector<pair<XcpSignal, double>> arrayAccessFrequencies;
		vector<pair<XcpSignal, double>> signalFrequencies;
		set<string> signalNames;
		for (const SelectedSignal * selectedSignal : selectedSignals)
		{
			const string location = busObject._name + ": " + selectedSignal->_signalName + " (" + selectedSignal->_vmmName + ")";
			if (!signalNames.insert(selectedSignal->_signalName).second)
			{
				throw runtime_error("SystemBuilderXcp::buildBus: " + location + " is selected more than once");
			}
			const McdMeasurement * measurement = nullptr;
			optional<uint32_t> arrayIndex;
			auto found = measurements.find(selectedSignal->_signalName);
			if (found != measurements.cend())
			{
				measurement = found->second;
			}
			else
			{
				string arrayName;
				uint32_t index = 0;
				if (VmmSignalCheck::toArrayAccess(selectedSignal->_signalName, arrayName, index))
				{
					found = measurements.find(arrayName);
					if (found != measurements.cend())
					{
						measurement = found->second;
						arrayIndex = index;
					}
				}
			}
			if (measurement == nullptr)
			{
				throw runtime_error("SystemBuilderXcp::buildBus: " + location + " not found");
			}
			double frequency_Hz = selectedSignal->_sampleFrequency_Hz;
			if (!(frequency_Hz > 0.0))
			{
				throw runtime_error("SystemBuilderXcp::buildBus: " + location + ": sample frequency "
					+ to_string(frequency_Hz) + " Hz is not greater than 0 Hz");
			}
			if (frequencyMax_Hz.has_value() && frequency_Hz > *frequencyMax_Hz)
			{
				frequency_Hz = *frequencyMax_Hz;
				this->_cappedSignalCount++;
			}
			const pair<XcpSignal, double> signalFrequency(SystemBuilderXcp::createSignal(*measurement, module, *selectedSignal,
				arrayIndex, location), frequency_Hz);
			if (arrayIndex.has_value())
			{
				arrayAccessFrequencies.push_back(signalFrequency);
			}
			else
			{
				signalFrequencies.push_back(signalFrequency);
			}
		}

		stable_sort(signalFrequencies.begin(), signalFrequencies.end(),
			[](const pair<XcpSignal, double> & a, const pair<XcpSignal, double> & b)
			{
				return a.first._ecuAddress < b.first._ecuAddress;
			});
		// Poll order of the old generator: measurements by address, then the elements of arrays
		// in the order of the selection. To be revised with the xcp refactoring.
		signalFrequencies.insert(signalFrequencies.end(), arrayAccessFrequencies.cbegin(), arrayAccessFrequencies.cend());
		vector<double> frequencies_Hz;
		for (pair<XcpSignal, double> & signalFrequency : signalFrequencies)
		{
			result._signals.push_back(move(signalFrequency.first));
			frequencies_Hz.push_back(signalFrequency.second);
		}
		this->buildPollLists(result, frequencies_Hz);
		return result;
	}

	void SystemBuilderXcp::buildIntervals(const optional<double> & frequencyMax_Hz, GeneratorSystem & system) const
	{
		for (const IntervalOdt & intervalOdt : this->_intervalOdts)
		{
			XcpOdtRef odtRef;
			odtRef._busIndex = SystemBuilderXcp::findBusIndex(system._xcpBusses, intervalOdt._busName);
			odtRef._odtIndex = intervalOdt._odtIndex;
			odtRef._pollListIndex = intervalOdt._pollListIndex;
			SystemBuilderBase::findOrCreateInterval(system._xcpIntervals, intervalOdt._frequency_Hz)._odts.push_back(odtRef);
		}
		if (this->_cappedSignalCount > 0)
		{
			this->logInfo(to_string(this->_cappedSignalCount) + " xcp signal(s) sampled with the maximum frequency of "
				+ LogHandler::doubleToString(*frequencyMax_Hz) + " Hz instead of the selected one");
		}
		SystemBuilderBase::sortIntervalsByFrequency(system._xcpIntervals);
		SystemBuilderXcp::sortIntervalOdts(system);
		SystemBuilderBase::assignIntervalIds(system._xcpIntervals, SystemConstants::IntervalId::XcpCanMin,
			SystemConstants::IntervalId::XcpCanMax, "xcp");
	}

	void SystemBuilderXcp::buildPollLists(XcpBus & bus, const vector<double> & frequencies_Hz)
	{
		vector<uint32_t> intervalTimes_ms;
		for (double frequency_Hz : frequencies_Hz)
		{
			intervalTimes_ms.push_back(static_cast<uint32_t>(1000.0 / frequency_Hz));
		}
		vector<uint32_t> pollListTimes_ms = intervalTimes_ms;
		sort(pollListTimes_ms.begin(), pollListTimes_ms.end());
		pollListTimes_ms.erase(unique(pollListTimes_ms.begin(), pollListTimes_ms.end()), pollListTimes_ms.end());
		for (uint32_t intervalTime_ms : pollListTimes_ms)
		{
			XcpPollList pollList;
			pollList._intervalTime_ms = intervalTime_ms;
			bus._pollLists.push_back(pollList);
		}

		for (size_t signalIndex = 0; signalIndex < bus._signals.size(); signalIndex++)
		{
			const size_t pollListIndex = static_cast<size_t>(lower_bound(pollListTimes_ms.cbegin(), pollListTimes_ms.cend(),
				intervalTimes_ms[signalIndex]) - pollListTimes_ms.cbegin());
			XcpPollList & pollList = bus._pollLists[pollListIndex];
			const uint32_t signalSize = bus._signals[signalIndex].size();
			uint32_t offset = 0;
			while (offset < signalSize)
			{
				XcpOdtEntry entry;
				entry._signalIndex = signalIndex;
				entry._signalOffset = offset;
				entry._size = static_cast<uint8_t>(min<uint32_t>(signalSize - offset, SystemConstants::XcpOdtSizeMax_Byte));
				XcpOdt odt;
				odt._entries.push_back(entry);
				pollList._odts.push_back(odt);

				IntervalOdt intervalOdt;
				intervalOdt._busName = bus._name;
				intervalOdt._frequency_Hz = frequencies_Hz[signalIndex];
				intervalOdt._odtIndex = pollList._odts.size() - 1;
				intervalOdt._pollListIndex = pollListIndex;
				this->_intervalOdts.push_back(intervalOdt);
				offset += entry._size;
			}
		}
	}

	XcpConversion SystemBuilderXcp::createConversion(const McdCompuMethod & compuMethod, const string & location)
	{
		const string prefix = "SystemBuilderXcp::createConversion: " + location + ": compu method "
			+ compuMethod._name.toString() + ": ";
		const McdConversionType type = compuMethod._conversionType;
		if (type != McdConversionType::RatFunc && compuMethod._coeffs.has_value())
		{
			throw runtime_error(prefix + "unused COEFFS");
		}
		if (type != McdConversionType::Linear && compuMethod._coeffsLinear.has_value())
		{
			throw runtime_error(prefix + "unused COEFFS_LINEAR");
		}
		if (type != McdConversionType::TabIntp && type != McdConversionType::TabNoIntp && type != McdConversionType::TabVerb
			&& !compuMethod._compuTabRef.toString().empty())
		{
			throw runtime_error(prefix + "unused COMPU_TAB_REF");
		}
		if (type != McdConversionType::Formula && compuMethod._formula.has_value())
		{
			throw runtime_error(prefix + "unused FORMULA");
		}
		if (!compuMethod._refUnit.toString().empty())
		{
			throw runtime_error(prefix + "REF_UNIT is not supported");
		}
		if (!compuMethod._statusStringRef.toString().empty())
		{
			throw runtime_error(prefix + "STATUS_STRING_REF is not supported");
		}

		XcpConversion result;
		result._comment = compuMethod._longIdentifier;
		switch (type)
		{
		case McdConversionType::Linear:
			if (!compuMethod._coeffsLinear.has_value())
			{
				throw runtime_error(prefix + "COEFFS_LINEAR missing");
			}
			{
				XcpLinearConversion linear;
				linear._a = compuMethod._coeffsLinear->_a;
				linear._b = compuMethod._coeffsLinear->_b;
				result._formula = linear;
			}
			break;
		case McdConversionType::RatFunc:
			if (!compuMethod._coeffs.has_value())
			{
				throw runtime_error(prefix + "COEFFS missing");
			}
			{
				XcpRationalConversion rational;
				rational._a = compuMethod._coeffs->_a;
				rational._b = compuMethod._coeffs->_b;
				rational._c = compuMethod._coeffs->_c;
				rational._d = compuMethod._coeffs->_d;
				rational._e = compuMethod._coeffs->_e;
				rational._f = compuMethod._coeffs->_f;
				result._formula = rational;
			}
			break;
		case McdConversionType::TabVerb:
			if (compuMethod._compuTabRef.toString().empty())
			{
				throw runtime_error(prefix + "COMPU_TAB_REF missing");
			}
			result._formula = XcpTableVerbConversion();
			break;
		default:
			throw runtime_error(prefix + "conversion type " + to_string(static_cast<int>(type)) + " is not supported");
		}
		return result;
	}

	XcpSignal SystemBuilderXcp::createSignal(const McdMeasurement & measurement, const McdModule & module,
		const SelectedSignal & selectedSignal, const optional<uint32_t> & arrayIndex, const string & location)
	{
		const string prefix = "SystemBuilderXcp::createSignal: " + location + ": ";
		SystemBuilderXcp::validateMeasurement(measurement, module, location);
		XcpSignal result;
		result._dataType = SystemBuilderXcp::dataType(measurement, location);
		result._comment = measurement._longIdentifier;
		result._displayName = selectedSignal._displayName;
		result._ecuAddress = measurement._ecuAddress.value();
		result._lowerLimit = measurement._lowerLimit;
		result._name = selectedSignal._signalName;
		result._physicalUnit = measurement._physicalUnit;
		result._upperLimit = measurement._upperLimit;

		// Arrays are defined by ARRAY_SIZE or by a MATRIX_DIM with one dimension.
		if (measurement._arraySize.has_value() && !measurement._matrixDim.empty())
		{
			throw runtime_error(prefix + "ARRAY_SIZE and MATRIX_DIM are defined");
		}
		const uint32_t arraySize = VmmSignalCheck::arraySize(measurement);
		if (!measurement._matrixDim.empty() && arraySize == 0)
		{
			throw runtime_error(prefix + "MATRIX_DIM with more than one dimension is not supported");
		}
		if (arrayIndex.has_value())
		{
			if (arraySize <= *arrayIndex)
			{
				throw runtime_error(prefix + "array index " + to_string(*arrayIndex) + " out of range, measurement has "
					+ to_string(arraySize) + " elements");
			}
			result._ecuAddress += *arrayIndex * result.elementSize();
		}
		else
		{
			result._elementCount = max<uint32_t>(arraySize, 1);
		}

		const string conversionName = measurement._conversion.toString();
		const McdCompuMethod * compuMethod = nullptr;
		for (auto it = module._compuMethods.cbegin(); compuMethod == nullptr && it != module._compuMethods.cend(); it++)
		{
			if (it->_name.toString() == conversionName)
			{
				compuMethod = &(*it);
			}
		}
		if (compuMethod != nullptr)
		{
			result._conversion = SystemBuilderXcp::createConversion(*compuMethod, location);
			result._physicalUnit = compuMethod->_physicalUnit;
		}
		else if (conversionName != McdMeasurement::ConversionNoCompuMethod)
		{
			throw runtime_error(prefix + "compu method " + conversionName + " not found");
		}
		return result;
	}

	XcpDataType SystemBuilderXcp::dataType(const McdMeasurement & measurement, const string & location)
	{
		XcpDataType result = XcpDataType::None;
		uint64_t mask = 0;
		switch (measurement._dataType)
		{
		case McdDataType::Float32Ieee:
			result = XcpDataType::Float32;
			mask = UINT32_MAX;
			break;
		case McdDataType::SByte:
			result = XcpDataType::Int8;
			mask = UINT8_MAX;
			break;
		case McdDataType::SLong:
			result = XcpDataType::Int32;
			mask = UINT32_MAX;
			break;
		case McdDataType::SWord:
			result = XcpDataType::Int16;
			mask = UINT16_MAX;
			break;
		case McdDataType::UByte:
			result = XcpDataType::UInt8;
			mask = UINT8_MAX;
			break;
		case McdDataType::ULong:
			result = XcpDataType::UInt32;
			mask = UINT32_MAX;
			break;
		case McdDataType::UWord:
			result = XcpDataType::UInt16;
			mask = UINT16_MAX;
			break;
		default:
			throw runtime_error("SystemBuilderXcp::dataType: " + location + ": data type "
				+ to_string(static_cast<int>(measurement._dataType)) + " is not supported");
		}
		// Masking single bits is not supported, the mask must cover the whole value.
		if ((measurement._bitMask & mask) != mask)
		{
			throw runtime_error("SystemBuilderXcp::dataType: " + location + ": BIT_MASK is not supported");
		}
		return result;
	}

	size_t SystemBuilderXcp::findBusIndex(const vector<XcpBus> & busses, const string & busName)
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
			throw runtime_error("SystemBuilderXcp::findBusIndex: xcp bus " + busName + " not found");
		}
		return result;
	}

	void SystemBuilderXcp::initializeBus(XcpBus & bus, const CanBusObject & busObject, const McdModule & module)
	{
		const string prefix = "SystemBuilderXcp::initializeBus: " + busObject._name + ": ";
		const XcpIfDataBase * ifData = nullptr;
		const XcpXcpOnCan * xcpOnCan = nullptr;
		if (busObject._type == CanBusType::XcpPlus)
		{
			const XcpPlusIfData & plusIfData = SystemBuilderXcp::findIfData<XcpPlusIfData>(module, busObject._name);
			ifData = &plusIfData;
			size_t count = 0;
			for (const XcpPlusXcpOnCan & candidate : plusIfData._xcpOnCans)
			{
				if (busObject._transportLayerInstance.empty()
					|| candidate._transportLayerInstance.value_or(string()) == busObject._transportLayerInstance)
				{
					xcpOnCan = &candidate;
					count++;
				}
			}
			if (count != 1)
			{
				throw runtime_error(prefix + to_string(count) + " XCP_ON_CAN with transport layer instance \""
					+ busObject._transportLayerInstance + "\" found, expected 1");
			}
		}
		else
		{
			const XcpIfData & classicIfData = SystemBuilderXcp::findIfData<XcpIfData>(module, busObject._name);
			ifData = &classicIfData;
			if (!classicIfData._xcpOnCan.has_value())
			{
				throw runtime_error(prefix + "XCP_ON_CAN missing");
			}
			xcpOnCan = &classicIfData._xcpOnCan.value();
		}

		const XcpCommonParameters parameters = ifData->_parameters.overruled(xcpOnCan->_parameters);
		if (!parameters._protocolLayer.has_value())
		{
			throw runtime_error(prefix + "PROTOCOL_LAYER missing");
		}
		const XcpProtocolLayer & protocolLayer = parameters._protocolLayer.value();
		if (protocolLayer._addressGranularity != XcpAddressGranularity::Byte)
		{
			throw runtime_error(prefix + "address granularity is not BYTE");
		}
		if (protocolLayer._byteOrder != XcpByteOrder::MsbLast)
		{
			throw runtime_error(prefix + "byte order is not MSB_LAST");
		}
		if (!xcpOnCan->_canIdMaster.has_value())
		{
			throw runtime_error(prefix + "CAN_ID_MASTER missing");
		}
		if (!xcpOnCan->_canIdSlave.has_value())
		{
			throw runtime_error(prefix + "CAN_ID_SLAVE missing");
		}

		bus._baudRate = busObject._baudRate;
		if (bus._baudRate == 0)
		{
			if (!xcpOnCan->_baudrate_Hz.has_value())
			{
				throw runtime_error(prefix + "baud rate neither in config nor in a2l");
			}
			bus._baudRate = xcpOnCan->_baudrate_Hz.value();
		}
		bus._hardwareId = busObject._hardwareId;
		bus._masterCanId = xcpOnCan->_canIdMaster->extendedId();
		bus._masterCanIdIsExtended = xcpOnCan->_canIdMaster->isExtended();
		bus._name = busObject._name;
		bus._slaveCanId = xcpOnCan->_canIdSlave->extendedId();
		bus._slaveCanIdIsExtended = xcpOnCan->_canIdSlave->isExtended();
		bus._t1_ms = protocolLayer._t1_ms;
		bus._t2_ms = protocolLayer._t2_ms;
		bus._t3_ms = protocolLayer._t3_ms;
		bus._t4_ms = protocolLayer._t4_ms;
		bus._t5_ms = protocolLayer._t5_ms;
		bus._t6_ms = protocolLayer._t6_ms;
		bus._t7_ms = protocolLayer._t7_ms;
		bus._usesSeedAndKey = protocolLayer._seedAndKeyExternalFunction.has_value();
	}

	void SystemBuilderXcp::sortIntervalOdts(GeneratorSystem & system)
	{
		for (XcpTraceInterval & interval : system._xcpIntervals)
		{
			stable_sort(interval._odts.begin(), interval._odts.end(), [&system](const XcpOdtRef & a, const XcpOdtRef & b)
			{
				const uint32_t addressA = system.xcpBus(a).odtAddress(system.xcpOdt(a));
				const uint32_t addressB = system.xcpBus(b).odtAddress(system.xcpOdt(b));
				return tie(a._busIndex, a._pollListIndex, addressA) < tie(b._busIndex, b._pollListIndex, addressB);
			});
		}
	}

	void SystemBuilderXcp::validateMeasurement(const McdMeasurement & measurement, const McdModule & module,
		const string & location)
	{
		const string prefix = "SystemBuilderXcp::validateMeasurement: " + location + ": ";
		if (measurement._addressType != McdAddressType::Direct)
		{
			throw runtime_error(prefix + "address type is not DIRECT");
		}
		if (!measurement._ecuAddress.has_value())
		{
			throw runtime_error(prefix + "ECU_ADDRESS missing");
		}
		if (measurement._ecuAddressExtension.value_or(0) != 0)
		{
			throw runtime_error(prefix + "ECU_ADDRESS_EXTENSION is not supported");
		}
		if (measurement._errorMask != 0)
		{
			throw runtime_error(prefix + "ERROR_MASK is not supported");
		}
		if (measurement._resolution > 1)
		{
			throw runtime_error(prefix + "resolution " + to_string(measurement._resolution) + " is not supported");
		}
		McdByteOrder byteOrder = measurement._byteOrder;
		if (byteOrder == McdByteOrder::None)
		{
			byteOrder = module._common._byteOrder;
		}
		if (byteOrder != McdByteOrder::MsbLast)
		{
			throw runtime_error(prefix + "byte order is not MSB_LAST");
		}
	}
}
