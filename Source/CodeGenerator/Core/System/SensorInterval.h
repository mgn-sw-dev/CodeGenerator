#pragma once

#include <CodeGenerator/Core/System/SystemConstants.h>
#include <CodeGenerator/Core/System/TraceInterval.h>
#include <string>

namespace CodeGenerator::Core::System
{

    /** Acceleration and angular rate of the bmi sensor, all samples since the last interval. */
    class BmiInterval : public TraceFileInterval
    {
    public:
        /** Frequency of acceleration and angular rate. */
        double _sampleFrequency_Hz;

        BmiInterval();
        /** @return Sample frequency in Hz as string. */
        std::string getSampleFrequencyAsString() const;
    protected:
        /** Minimum and maximum differ if the samples cannot be split evenly between the
         *  intervals. The size does not depend on @p system. */
        TraceIntervalSize calculatePayloadSize(const GeneratorSystem & system) const override;
        /** Sample frequency. */
        std::string detailStringForLog(const GeneratorSystem & system) const override;
    private:
        using DataTypeSize = SystemConstants::DataTypeSize;

        static constexpr uint32_t SampleCountSize_byte = DataTypeSize::UInt32_byte;
        static constexpr uint32_t TimestampSize_byte = DataTypeSize::Int64_byte;
        /** Timestamp of the first sample and number of samples. */
        static constexpr uint32_t SamplesHeaderSize_byte = TimestampSize_byte + SampleCountSize_byte;
        /** Acceleration and angular rate in x, y and z. */
        static constexpr uint32_t SampleValueCount = 6;
        static constexpr uint32_t SampleValueSize_byte = DataTypeSize::Float64_byte;
        /** Each sample has its own timestamp. */
        static constexpr uint32_t SampleSize_byte = TimestampSize_byte + SampleValueCount * SampleValueSize_byte;
    };

    /** Single value of a sensor, for example pressure or temperature. The firmware does not
     *  write the interval if the value is invalid. */
    class SensorValueInterval : public TraceFileInterval
    {
    public:
        /** */
        SensorValueInterval(uint8_t id, const std::string & name);
    protected:
        /** Always with value, because the interval is not written without a valid one. The size
         *  does not depend on @p system. */
        TraceIntervalSize calculatePayloadSize(const GeneratorSystem & system) const override;
    private:
        using DataTypeSize = SystemConstants::DataTypeSize;

        static constexpr uint32_t ValidSize_byte = DataTypeSize::Bool8_byte;
        static constexpr uint32_t ValueSize_byte = DataTypeSize::Float64_byte;
    };

}
