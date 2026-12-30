#pragma once

#include <CodeGenerator/Core/Database/SelectedSignal.h>
#include <Extern/Nlohmann/json.hpp>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace CodeGenerator::Core::Database
{

    class SelectionTable
    {
    public:
        std::vector<SelectedSignal> _selectedSignals;

        /** @param signalType type set for every parsed signal. */
        SelectionTable(SelectedSignalType signalType);
        virtual ~SelectionTable() = default;
        /** */
        void clear();
        /** */
        bool hasValue() const;
        /** @throw runtime_error if selection table file does not exist. */
        void loadJsonFile(const std::filesystem::path & selectionTablePath);
        /** Parses every signal of the loaded json array: the common fields here, the
         *  bus specific ones in @ref parseSignal.
         *  @throw runtime_error if the json is no array.
         *  @throw runtime_error naming the signal index if a signal is invalid. */
        void parse();

    protected:
        /** Fields that only the signal list of this bus type has. The common fields
         *  are already set in @p signal.
         *  @throw exception if a field is missing or invalid. */
        virtual void parseSignal(const nlohmann::json & jsonSignal, SelectedSignal & signal) const = 0;

    private:
        nlohmann::json _jsonRootObject;
        SelectedSignalType _signalType;

        /** Fields every signal list has: signalName, sampleRateInHz and the optional
         *  displayName, which defaults to the signal name.
         *  @throw json::exception if a required field is missing. */
        void parseCommonFields(const nlohmann::json & jsonSignal, SelectedSignal & signal) const;
        /** Name used in error messages. */
        static std::string signalTypeToString(SelectedSignalType signalType);
    };

    class CanSelectionTable : public SelectionTable
    {
    public:
        CanSelectionTable();

    protected:
        /** Properties canDbc.fileName, canMessage.name and canMessage.frameId. */
        virtual void parseSignal(const nlohmann::json & jsonSignal, SelectedSignal & signal) const override;

    private:
        /** Frame ID of the signal list as hex string, for example "0x8ff000b".
         *  @throw runtime_error if the string is no hex value that fits in uint32. */
        static uint32_t parseFrameId(const std::string & frameIdString);
    };

    class LinSelectionTable : public SelectionTable
    {
    public:
        LinSelectionTable();

    protected:
        /** Properties linLdf.fileName, linFrame.id and linFrame.name. */
        virtual void parseSignal(const nlohmann::json & jsonSignal, SelectedSignal & signal) const override;
    };

    class XcpSelectionTable : public SelectionTable
    {
    public:
        XcpSelectionTable();

    protected:
        /** Property xcpA2l.fileName. Whether a signal is sampled via XCP or XCP+
         *  is taken from the bus type in the config. */
        virtual void parseSignal(const nlohmann::json & jsonSignal, SelectedSignal & signal) const override;
    };

}
