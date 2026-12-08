#pragma once

#include <OptiScan/Core/Database/SelectedSignal.h>
#include <Extern/Nlohmann/json.hpp>
#include <filesystem>
#include <vector>

namespace OptiScan::Core::Database
{

    class SelectionTable 
    {
    public:
        std::vector<SelectedSignal> _selectedSignals;

        SelectionTable();
        virtual ~SelectionTable() = default;
        /** */
        void clear();
        /** */
        bool hasValue() const;
        /** @throw runtime_error if selection table file does not exist. */
        void loadJsonFile(const std::filesystem::path & selectionTablePath);
        /** */
        virtual void parse() = 0;

    protected:
        nlohmann::json _jsonRootObject;

        /** Fields every signal list has: signalName, sampleRateInHz and the optional
         *  displayName, which defaults to the signal name.
         *  @throw json::exception if a required field is missing. */
        static void parseCommonFields(const nlohmann::json & jsonSignal, SelectedSignalType signalType,
            SelectedSignal & signal);
    };

    class CanSelectionTable : public SelectionTable
    {
    public:
        CanSelectionTable();
        /** */
        virtual void parse() override;
    private:
        /** @throw runtime_error if the string is no hex value that fits in uint32. */
        static uint32_t parseFrameId(const std::string & frameIdString);
    };

    class LinSelectionTable : public SelectionTable
    {
    public:
        LinSelectionTable();
        /** */
        virtual void parse() override;
    };

    class XcpSelectionTable : public SelectionTable
    {
    public:
        XcpSelectionTable();
        /** */
        virtual void parse() override;
    };

}
