#include <VmmParser/A2l/A2lParser.h>
#include <VmmParser/Common/FileException.h>
#include <gtest/gtest.h>
#include <sstream>
#include <string>

using namespace VmmParser::A2l;
using namespace VmmParser::A2l::Mcd;
using namespace VmmParser::Common;
using namespace std;

namespace VmmParserTest::A2l
{
	/** Parses an a2l with one module given as text. */
	static A2lDatabase parseA2l(const string & moduleContent)
	{
		istringstream input("ASAP2_VERSION 1 61\n"
			"/begin PROJECT TestProject \"Project for tests\"\n"
			"/begin MODULE TestModule \"\"\n"
			+ moduleContent +
			"/end MODULE\n"
			"/end PROJECT\n");
		A2lParser parser(&input);
		A2lDatabase result;
		parser.parse(result);
		return result;
	}

	TEST(A2lParserTest, readsMeasurement)
	{
		const A2lDatabase database = parseA2l(
			"/begin MEASUREMENT Speed \"Engine speed\"\n"
			"	UWORD SpeedMethod 1 100 0 8000\n"
			"	ECU_ADDRESS 0x50014A48\n"
			"/end MEASUREMENT\n");

		EXPECT_EQ(database._project._name.toString(), "TestProject");
		ASSERT_EQ(database._project._modules.size(), 1u);
		ASSERT_EQ(database._project._modules[0]._measurements.size(), 1u);
		const McdMeasurement & measurement = database._project._modules[0]._measurements[0];
		EXPECT_EQ(measurement._name.toString(), "Speed");
		EXPECT_EQ(measurement._longIdentifier, "Engine speed");
		EXPECT_EQ(measurement._dataType, McdDataType::UWord);
		EXPECT_EQ(measurement._conversion.toString(), "SpeedMethod");
		EXPECT_DOUBLE_EQ(measurement._lowerLimit, 0.0);
		EXPECT_DOUBLE_EQ(measurement._upperLimit, 8000.0);
		ASSERT_TRUE(measurement._ecuAddress.has_value());
		EXPECT_EQ(measurement._ecuAddress.value(), 0x50014A48u);
	}

	TEST(A2lParserTest, readsCompuMethod)
	{
		const A2lDatabase database = parseA2l(
			"/begin COMPU_METHOD SpeedMethod \"\"\n"
			"	RAT_FUNC \"%8.3\" \"rpm\"\n"
			"	COEFFS 0 8 0 0 0 1\n"
			"/end COMPU_METHOD\n");

		ASSERT_EQ(database._project._modules.size(), 1u);
		ASSERT_EQ(database._project._modules[0]._compuMethods.size(), 1u);
		const McdCompuMethod & method = database._project._modules[0]._compuMethods[0];
		EXPECT_EQ(method._name.toString(), "SpeedMethod");
		EXPECT_EQ(method._conversionType, McdConversionType::RatFunc);
		EXPECT_EQ(method._physicalUnit, "rpm");
		ASSERT_TRUE(method._coeffs.has_value());
		EXPECT_DOUBLE_EQ(method._coeffs->_b, 8.0);
		EXPECT_DOUBLE_EQ(method._coeffs->_f, 1.0);
	}

	TEST(A2lParserTest, skipsIfDataWithoutParser)
	{
		const A2lDatabase database = parseA2l(
			"/begin MEASUREMENT Speed \"\"\n"
			"	UBYTE NO_COMPU_METHOD 1 100 0 255\n"
			"	/begin IF_DATA UNKNOWN_INTERFACE\n"
			"		0x0101\n"
			"	/end IF_DATA\n"
			"/end MEASUREMENT\n");

		ASSERT_EQ(database._project._modules.size(), 1u);
		ASSERT_EQ(database._project._modules[0]._measurements.size(), 1u);
		EXPECT_TRUE(database._project._modules[0]._measurements[0]._ifDatas.empty());
	}

	TEST(A2lParserTest, throwsOnUnknownDataType)
	{
		EXPECT_THROW(parseA2l(
			"/begin MEASUREMENT Speed \"\"\n"
			"	UNKNOWN_TYPE NO_COMPU_METHOD 1 100 0 255\n"
			"/end MEASUREMENT\n"), FormatException);
	}

}
