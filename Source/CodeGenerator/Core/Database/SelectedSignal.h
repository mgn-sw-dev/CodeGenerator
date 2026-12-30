#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace CodeGenerator::Core::Database
{

    enum class SelectedSignalType : uint8_t
    {
        Unknown = 0,
        Can     = 1,
        Lin     = 2,
        Xcp     = 3,
    };

    class SelectedSignal
    {
    public:
        /** Name of the bus from the config the signal is assigned to. */
        std::string _busName;
        std::string _displayName;
        /** Can and lin only, xcp signals have no frame. */
        std::optional<uint32_t> _frameId;
        /** Can and lin only, xcp signals have no frame. */
        std::string _frameName;
        uint8_t _hardwareId;
        double _sampleFrequency_Hz;
        std::string _signalName;
        SelectedSignalType _signalType;
        /** Name of the referenced dbc, ldf or a2l without extension. The file type
         *  follows from @ref _signalType. */
        std::string _vmmName;
        bool _xcpPlus;

        SelectedSignal();
        /** */
        void clear();
    };

}
