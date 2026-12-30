#pragma once

#include <string>

namespace CodeGenerator::Core::Generator
{

    /** Keys of the json data the generators create: values for the templates and the content of
     *  the specifications. The templates in Generator/Templates use the same names, a key
     *  renamed here has to be renamed there too. */
    class SystemGeneratorConstants
    {
    public:
        static inline const std::string BaudRate = "BaudRate";
        static inline const std::string BitLength = "BitLength";
        static inline const std::string BmiSensor = "BmiSensor";
        static inline const std::string Bus = "Bus";
        static inline const std::string BusName = "BusName";
        static inline const std::string ByteLength = "ByteLength";
        static inline const std::string ByteOrder = "ByteOrder";
        static inline const std::string CanBusLoadInterval = "CanBusLoadInterval";
        static inline const std::string CanBusses = "CanBusses";
        static inline const std::string CanIntervals = "CanIntervals";
        static inline const std::string Choices = "Choices";
        static inline const std::string Comment = "Comment";
        static inline const std::string Conversion = "Conversion";
        static inline const std::string Core0BufferSize_MiB = "Core0BufferSize_MiB";
        static inline const std::string CutOffFrequency_Hz = "CutOffFrequency_Hz";
        static inline const std::string DataBaudRate = "DataBaudRate";
        static inline const std::string DataType = "DataType";
        static inline const std::string Date = "Date";
        static inline const std::string Day = "Day";
        static inline const std::string DebugInterval = "DebugInterval";
        static inline const std::string Description = "Description";
        static inline const std::string DirectBufferSize_byte = "DirectBufferSize_byte";
        static inline const std::string Dm1Interval = "Dm1Interval";
        static inline const std::string EcuAddress = "EcuAddress";
        static inline const std::string Entries = "Entries";
        static inline const std::string EntryTimestampHeaderType = "EntryTimestampHeaderType";
        static inline const std::string ExtensionCountMax = "ExtensionCountMax";
        static inline const std::string ExtensionTime_mus = "ExtensionTime_mus";
        static inline const std::string Filetype = "Filetype";
        static inline const std::string FrameDataSize = "FrameDataSize";
        static inline const std::string Frames = "Frames";
        static inline const std::string Frequency_Hz = "Frequency_Hz";
        static inline const std::string GenerationTime = "GenerationTime";
        static inline const std::string GpsInterval = "GpsInterval";
        static inline const std::string GpsSources = "GpsSources";
        static inline const std::string Hardware = "Hardware";
        static inline const std::string HasBmiSensor = "HasBmiSensor";
        static inline const std::string HasCanBusLoadInterval = "HasCanBusLoadInterval";
        static inline const std::string HasDm1Interval = "HasDm1Interval";
        static inline const std::string HasGpsSources = "HasGpsSources";
        static inline const std::string HasPressureSensor = "HasPressureSensor";
        static inline const std::string HasStandardTrace = "HasStandardTrace";
        static inline const std::string Id = "Id";
        static inline const std::string IncludeOnlyValidData = "IncludeOnlyValidData";
        static inline const std::string Interval = "Interval";
        static inline const std::string IntervalId = "IntervalId";
        static inline const std::string IntervalIndex = "IntervalIndex";
        static inline const std::string IntervalOffset = "IntervalOffset";
        static inline const std::string Intervals = "Intervals";
        static inline const std::string IntervalTime_ms = "IntervalTime_ms";
        static inline const std::string IsFd = "IsFd";
        static inline const std::string IsMultiplexed = "IsMultiplexed";
        static inline const std::string IsMultiplexor = "IsMultiplexor";
        static inline const std::string IsOptional = "IsOptional";
        static inline const std::string ItemEntries = "ItemEntries";
        static inline const std::string LinBusses = "LinBusses";
        static inline const std::string Linear = "Linear";
        static inline const std::string LinIntervals = "LinIntervals";
        static inline const std::string LowerLimit = "LowerLimit";
        static inline const std::string Major = "Major";
        static inline const std::string MasterCanId = "MasterCanId";
        static inline const std::string Maximum = "Maximum";
        static inline const std::string Message = "Message";
        static inline const std::string MessageByteLength = "MessageByteLength";
        static inline const std::string MessageDataSize = "MessageDataSize";
        static inline const std::string MessageName = "MessageName";
        static inline const std::string MessageOffset = "MessageOffset";
        static inline const std::string Messages = "Messages";
        static inline const std::string Minimum = "Minimum";
        static inline const std::string Minor = "Minor";
        static inline const std::string Month = "Month";
        static inline const std::string Multiplexor = "Multiplexor";
        static inline const std::string MultiplexorSwitchValue = "MultiplexorSwitchValue";
        static inline const std::string Name = "Name";
        static inline const std::string OdtDataSize = "OdtDataSize";
        static inline const std::string Odts = "Odts";
        static inline const std::string Offset = "Offset";
        static inline const std::string OutputDataRate = "OutputDataRate";
        static inline const std::string PhysicalUnit = "PhysicalUnit";
        static inline const std::string PollLists = "PollLists";
        static inline const std::string PrefetchTime_mus = "PrefetchTime_mus";
        static inline const std::string PressureSensor = "PressureSensor";
        static inline const std::string Rational = "Rational";
        static inline const std::string RecordTime_mus = "RecordTime_mus";
        static inline const std::string SampleFrequency_Hz = "SampleFrequency_Hz";
        static inline const std::string Scale = "Scale";
        static inline const std::string SelectedSignals = "SelectedSignals";
        static inline const std::string SharedBufferTime_s = "SharedBufferTime_s";
        static inline const std::string SharedCapacity = "SharedCapacity";
        static inline const std::string SharedInterval_ms = "SharedInterval_ms";
        static inline const std::string SharedInterval_s = "SharedInterval_s";
        static inline const std::string Signal = "Signal";
        static inline const std::string SignalBitSize = "SignalBitSize";
        static inline const std::string SignalByteSize = "SignalByteSize";
        static inline const std::string SignalEcuAddress = "SignalEcuAddress";
        static inline const std::string SignalName = "SignalName";
        static inline const std::string SignalOffset = "SignalOffset";
        static inline const std::string SignalPadBitSize = "SignalPadBitSize";
        static inline const std::string Signals = "Signals";
        static inline const std::string Size = "Size";
        static inline const std::string SlaveCanId = "SlaveCanId";
        static inline const std::string StandardTrace = "StandardTrace";
        static inline const std::string StartBit = "StartBit";
        static inline const std::string SystemName = "SystemName";
        static inline const std::string T1_ms = "T1_ms";
        static inline const std::string T2_ms = "T2_ms";
        static inline const std::string T3_ms = "T3_ms";
        static inline const std::string T4_ms = "T4_ms";
        static inline const std::string T5_ms = "T5_ms";
        static inline const std::string T6_ms = "T6_ms";
        static inline const std::string T7_ms = "T7_ms";
        static inline const std::string TableVerb = "TableVerb";
        static inline const std::string TemperatureInterval = "TemperatureInterval";
        static inline const std::string Text = "Text";
        static inline const std::string TraceFileName = "TraceFileName";
        static inline const std::string Type = "Type";
        static inline const std::string Unit = "Unit";
        static inline const std::string UpperLimit = "UpperLimit";
        static inline const std::string UsesSeedAndKey = "UsesSeedAndKey";
        static inline const std::string ValidFlagStyle = "ValidFlagStyle";
        static inline const std::string Value = "Value";
        static inline const std::string Values = "Values";
        static inline const std::string ValueType = "ValueType";
        static inline const std::string Variant = "Variant";
        static inline const std::string Version = "Version";
        static inline const std::string XcpBusses = "XcpBusses";
        static inline const std::string XcpCanIntervals = "XcpCanIntervals";
        static inline const std::string XcpIntervals = "XcpIntervals";
        static inline const std::string Year = "Year";
    };

}
