#pragma once

#include <CodeGenerator/Core/System/SystemConstants.h>
#include <CodeGenerator/Core/System/TraceInterval.h>

namespace CodeGenerator::Core::System
{

    /** Position of the vehicle. The firmware does not write the interval without a valid position. */
    class GpsInterval : public TraceFileInterval
    {
    public:
        GpsInterval();
    protected:
        /** The size does not depend on @p system. */
        TraceIntervalSize calculatePayloadSize(const GeneratorSystem & system) const override;
    private:
        using DataTypeSize = SystemConstants::DataTypeSize;

        /** Latitude, longitude and altitude. */
        static constexpr uint32_t CoordinateCount = 3;
        static constexpr uint32_t CoordinateSize_byte = DataTypeSize::Float64_byte;
        /** Coordinates of the internal gps. */
        static constexpr uint32_t EdgeCoordinatesSize_byte = CoordinateCount * CoordinateSize_byte;
        /** Id of the source of a coordinate. */
        static constexpr uint32_t SourceIdSize_byte = DataTypeSize::UInt8_byte;
        /** Coordinates of the used sources, each with the id of its source. */
        static constexpr uint32_t UsedCoordinatesSize_byte = CoordinateCount * (SourceIdSize_byte + CoordinateSize_byte);
    };

}
