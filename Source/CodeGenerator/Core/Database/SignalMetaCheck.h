#pragma once

#include <CodeGenerator/Core/Database/CanDatabase.h>
#include <CodeGenerator/Core/Database/LinDatabase.h>
#include <CodeGenerator/Core/Database/SelectedSignal.h>
#include <VmmParser/Dbc/DbcDatabase.h>
#include <VmmParser/Ldf/LdfDatabase.h>
#include <cstdint>
#include <string>
#include <vector>

namespace CodeGenerator::Core::Database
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

    /** Checks that the meta data of the selected can and lin signals in their vmm
     *  can be represented by the signal:
     *  - minimum <= maximum
     *  - minimum and maximum lie in the physical range given by bit length, sign,
     *    factor and offset; if not, a hint is added when factor and offset seem to
     *    be applied twice (known problem of the arxml to dbc conversion)
     *  - every lookup value (SNA, ERR, ...) fits into the raw range.
     *  Where a lookup value lies relative to the range is not checked, every
     *  combination can be valid. Ranges with minimum == maximum (e.g. 0 / 0, not set)
     *  are skipped. */
    class SignalMetaCheck
    {
    public:
        std::vector<SignalMetaIssue> _signalIssues;

        SignalMetaCheck();
        /** Checks every can signal of @p foundSignals in the dbc it references.
         *  Lookup values are taken from the value descriptions (VAL_) of the signal. */
        void checkCanSignals(const std::vector<SelectedSignal> & foundSignals, const std::vector<CanDatabase> & canDatabases);
        /** Checks every lin signal of @p foundSignals in the ldf it references.
         *  Ranges are the raw ranges of the physical values, lookup values the
         *  logical values of the encoding type of the signal. */
        void checkLinSignals(const std::vector<SelectedSignal> & foundSignals, const std::vector<LinDatabase> & linDatabases);
        /** */
        void clear();

    private:
        /** Adds @p signal with @p issues if there are any. */
        void addIssues(const SelectedSignal & signal, const std::vector<std::string> & issues);
        /** @param valueDescriptions may be nullptr. */
        static std::vector<std::string> checkDbcSignal(const VmmParser::Dbc::DbcSignal & dbcSignal,
            const VmmParser::Dbc::DbcSignalValueDescriptions * valueDescriptions);
        /** */
        static std::vector<std::string> checkLdfSignal(const VmmParser::Ldf::LinSignal & linSignal,
            const VmmParser::Ldf::LinSignalEncodingType & encodingType);
        /** @return the encoding type the signal representations assign to @p signalName or nullptr. */
        static const VmmParser::Ldf::LinSignalEncodingType * findEncodingType(const VmmParser::Ldf::LdfDatabase & ldfDatabase,
            const std::string & signalName);
        /** @return the signal named @p signalName or nullptr. */
        static const VmmParser::Ldf::LinSignal * findLinSignal(const VmmParser::Ldf::LdfDatabase & ldfDatabase,
            const std::string & signalName);
        /** @return the value descriptions of signal @p signalName in message @p messageId or nullptr. */
        static const VmmParser::Dbc::DbcSignalValueDescriptions * findValueDescriptions(const VmmParser::Dbc::DbcDatabase & dbcDatabase,
            uint32_t messageId, const std::string & signalName);
        /** "[minimum|maximum]" */
        static std::string rangeToString(double minimum, double maximum);
        /** Shortest text that keeps 15 significant digits, e.g. "0.1" or "65535". */
        static std::string toString(double value);
    };

}
