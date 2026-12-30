#pragma once

#include <string>

namespace CodeGenerator::Core::Generator
{

    /** Fixed values in the specifications. The trace reader knows them, so they must not
     *  change. The keys are in @ref SystemGeneratorConstants. */
    class SpecificationConstants
    {
    public:
        /** Types of signals, busses and intervals. */
        struct Type
        {
            static inline const std::string Bool8 = "Bool8";
            static inline const std::string Bytestream = "Bytestream";
            static inline const std::string CanBusStatus = "CanBusStatus";
            static inline const std::string Float32 = "Float32";
            static inline const std::string Float64 = "Float64";
            static inline const std::string Int16 = "Int16";
            static inline const std::string Int32 = "Int32";
            static inline const std::string Int64_us = "Int64[us]";
            static inline const std::string Int8 = "Int8";
            static inline const std::string LinBusStatus = "LinBusStatus";
            static inline const std::string List = "List";
            static inline const std::string Logical = "Logical";
            static inline const std::string Physical = "Physical";
            static inline const std::string Signed = "Signed";
            static inline const std::string String16 = "String16";
            static inline const std::string UInt16 = "UInt16";
            static inline const std::string UInt32 = "UInt32";
            static inline const std::string UInt8 = "UInt8";
            static inline const std::string Unsigned = "Unsigned";
            static inline const std::string XcpCanBusStatus = "XcpCanBusStatus";
        };

        /** Size of the flag that tells whether the data is valid. */
        struct ValidFlagStyle
        {
            static inline const std::string Bool1 = "Bool1";
            static inline const std::string Bool8 = "Bool8";
        };
    };

}
