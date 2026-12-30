#pragma once

#include <CodeGenerator/Core/Config/ConfigDatabaseBus.h>

namespace CodeGenerator::Core::Config
{

    class LinBusObject : public BusObject
    {
    public:
        std::string _ldfName;

        LinBusObject() = default;
        void clear() override;
    };

}
