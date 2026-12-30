#pragma once

#include <cstdint>
#include <string>
#include <utility>

namespace VmmParser::Common
{
    class TokenReaderUtils 
    {
    public:
        /** @throws FormatException. */
        static uint32_t literalHexIntegerTokenTextToUInt32(const std::string & tokenText);
        /** @throws FormatException. */
        static uint64_t literalHexIntegerTokenTextToUInt64(const std::string & tokenText);
        /** @throws FormatException. */
        static int64_t literalIntegerTokenTextToInt64(const std::string & tokenText);
        /** @throws FormatException. */
        static uint32_t literalIntegerTokenTextToUInt32(const std::string & tokenText);
        /** @throws FormatException. */
        static uint64_t literalIntegerTokenTextToUInt64(const std::string & tokenText);
        /** @throws FormatException. */
        static double literalRealTokenTextToDouble(const std::string & tokenText);
        /**  @throws FormatException. */
        static std::string literalStringTokenTextToString(const std::string & tokenText);
        /**  @throws FormatException. */
        static std::string literalStringTokenTextWithNestedStringToString(const std::string & tokenText);
        /** @throws FormatException. */
        static std::pair<uint8_t, uint8_t> literalStringTokenTextToVersionPair(const std::string_view & tokenText);
    private:
        TokenReaderUtils() = default;
        /** Reads a real number independent of the compiler, GCC 11 for Windows has no from_chars
         *  for them.
         *  @return true if the whole text is a number in the range of double. */
        static bool tryParseReal(const char * first, const char * last, double & value);
    };

}
