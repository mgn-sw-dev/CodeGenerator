#pragma once

#include <CodeGenerator/Core/Config/ConfigDatabase.h>
#include <CodeGenerator/Core/Database/CanDatabase.h>
#include <CodeGenerator/Core/System/GeneratorSystem.h>
#include <CodeGenerator/Core/System/SystemBuilderBase.h>
#include <cstdint>
#include <string>
#include <vector>

namespace CodeGenerator::Core::System
{

    /** Builds the standard trace of the @ref GeneratorSystem from config and dbcs. */
    class SystemBuilderStandardTrace : public SystemBuilderBase
    {
    public:
        SystemBuilderStandardTrace();
        /** Sets @ref GeneratorSystem::_standardTrace if the config has a standard trace.
         *  Requires the can busses of @p system.
         *  @throw runtime_error if a referenced bus or trigger signal does not exist.
         *  @throw runtime_error if the trace does not fit in the memory of the firmware. */
        void build(const Config::ConfigDatabase & configDatabase, const std::vector<Database::CanDatabase> & canDatabases,
            GeneratorSystem & system) const;
    private:
        /** Message with a cycle time in the dbc. */
        struct CyclicMessage
        {
            double _cycleTime_ms = 0.0;
            uint32_t _size_byte = 0;
        };

        /** @throw runtime_error if a buffer exceeds its maximum. */
        void checkMemory(const StandardTraceSetup & standardTrace) const;
        /** Checks the busses and signals of the triggers.
         *  @throw runtime_error listing everything that is not found. */
        static void checkTriggers(const std::vector<Config::Trigger> & triggers,
            const std::vector<Config::CanBusObject> & canBusses, const std::vector<Database::CanDatabase> & canDatabases);
        /** Problem of the trigger signal, empty if it exists in its dbc. */
        static std::string checkTriggerSignal(const Config::CanTriggerSignal & signal,
            const std::vector<Config::CanBusObject> & canBusses, const std::vector<Database::CanDatabase> & canDatabases);
        /** Cycle time in ms, 0 if the attribute is not a number. */
        static double cycleTime_ms(const VmmParser::Dbc::DbcAttributeValue & value);
        /** Bus of type Standard or Fd named @p busName, nullptr if there is none. */
        static const Config::CanBusObject * findDbcBus(const std::vector<Config::CanBusObject> & canBusses,
            const std::string & busName);
        /** Sets messages and data per second of @p bus from the cyclic messages of all dbcs of
         *  @p canBus, rounded up. A message id defined in several dbcs is one message on the bus:
         *  it counts once, with its shortest cycle time and its largest size. */
        static void setExpectedLoad(StandardTraceBus & bus, const Config::CanBusObject & canBus,
            const std::vector<Database::CanDatabase> & canDatabases);
    };

}
