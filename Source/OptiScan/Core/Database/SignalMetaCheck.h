#pragma once

#include <OptiScan/Core/Database/CanDatabase.h>
#include <OptiScan/Core/Database/LinDatabase.h>
#include <OptiScan/Core/Database/SelectedSignal.h>
#include <OptiScan/Parser/Dbc/DbcDatabase.h>
#include <OptiScan/Parser/Ldf/LdfDatabase.h>
#include <cstdint>
#include <string>
#include <vector>

namespace OptiScan::Core::Database
{

    /** A selected signal whose meta data in its vmm is not plausible. */
    struct SignalMetaIssue
    {
        std::string _busName;
        std::string _frameName;
        /** One entry per finding. */
        std::vector<std::string> _issues;
        std::string _signalName;
        std::string _vmmName;
    };

    /** Checks the meta data of the selected can and lin signals in their vmm:
     *  the range against the raw range given by bit length, sign, factor and offset,
     *  and the special values SNA, ERR and RES against raw range and range.
     *  Ranges with minimum == maximum (e.g. 0 / 0, not set) are skipped. */
    class SignalMetaCheck
    {
    public:
        std::vector<SignalMetaIssue> _signalIssues;

        SignalMetaCheck();
        /** Checks every can signal of @p foundSignals in the dbc it references.
         *  Special values are taken from the value descriptions (VAL_) of the signal. */
        void checkCanSignals(const std::vector<SelectedSignal> & foundSignals, const std::vector<CanDatabase> & canDatabases);
        /** Checks every lin signal of @p foundSignals in the ldf it references.
         *  Ranges are the raw ranges of the physical values, special values the
         *  logical values of the encoding type of the signal. */
        void checkLinSignals(const std::vector<SelectedSignal> & foundSignals, const std::vector<LinDatabase> & linDatabases);
        /** */
        void clear();

    private:
        /** Adds @p signal with @p issues if there are any. */
        void addIssues(const SelectedSignal & signal, const std::vector<std::string> & issues);
        /** @param valueDescriptions may be nullptr. */
        static std::vector<std::string> checkDbcSignal(const Parser::Dbc::DbcSignal & dbcSignal,
            const Parser::Dbc::DbcSignalValueDescriptions * valueDescriptions);
        /** */
        static std::vector<std::string> checkLdfSignal(const Parser::Ldf::LinSignal & linSignal,
            const Parser::Ldf::LinSignalEncodingType & encodingType);
        /** @return the encoding type the signal representations assign to @p signalName or nullptr. */
        static const Parser::Ldf::LinSignalEncodingType * findEncodingType(const Parser::Ldf::LdfDatabase & ldfDatabase,
            const std::string & signalName);
        /** @return the signal named @p signalName or nullptr. */
        static const Parser::Ldf::LinSignal * findLinSignal(const Parser::Ldf::LdfDatabase & ldfDatabase,
            const std::string & signalName);
        /** @return the value descriptions of signal @p signalName in message @p messageId or nullptr. */
        static const Parser::Dbc::DbcSignalValueDescriptions * findValueDescriptions(const Parser::Dbc::DbcDatabase & dbcDatabase,
            uint32_t messageId, const std::string & signalName);
        /** True for SNA, ERR and RES, compared case sensitive. */
        static bool isSpecialValue(const std::string & description);
        /** "[minimum|maximum]" */
        static std::string rangeToString(double minimum, double maximum);
        /** Shortest text that keeps 15 significant digits, e.g. "0.1" or "65535". */
        static std::string toString(double value);
    };

}
