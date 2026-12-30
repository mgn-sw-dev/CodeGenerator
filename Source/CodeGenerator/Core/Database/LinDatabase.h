#pragma once

#include <VmmParser/Ldf/LdfDatabase.h>
#include <VmmParser/Ldf/LdfModes.h>
#include <filesystem>
#include <string>

namespace CodeGenerator::Core::Database
{

    class LinDatabase 
    {
    public:
        VmmParser::Ldf::LdfDatabase _ldfDatabase;
        std::string _name;

        LinDatabase();
        /** */
        void clear();
        /** @throw runtime_error if dbcPath does not exist.
         *  @throw runtime_error if dbcPath could not be opened. */
        void loadLdfDatabase(const std::filesystem::path & ldfPath, const VmmParser::Ldf::LdfModes & ldfModes);
    };
    
}
