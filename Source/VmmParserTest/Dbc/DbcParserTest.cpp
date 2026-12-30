#include <VmmParser/Common/FileException.h>
#include <VmmParser/Dbc/DbcParser.h>
#include <gtest/gtest.h>
#include <sstream>
#include <string>

using namespace VmmParser::Common;
using namespace VmmParser::Dbc;
using namespace std;

namespace VmmParserTest::Dbc
{
	/** Parses a dbc given as text. */
	static DbcDatabase parseDbc(const string & text)
	{
		istringstream input(text);
		DbcParser parser(&input);
		DbcDatabase result;
		parser.parse(result);
		return result;
	}

	static const string Header = "VERSION \"1.0\"\n\nNS_ :\n\nBS_:\n\nBU_: Ecu Tester\n\n";

	TEST(DbcParserTest, readsMessageWithSignals)
	{
		const DbcDatabase database = parseDbc(Header +
			"BO_ 256 Engine: 8 Ecu\n"
			" SG_ Speed : 0|16@1+ (0.125,0) [0|8031.875] \"rpm\" Tester\n"
			" SG_ Temperature : 23|8@0- (1,-40) [-40|210] \"degC\" Tester\n");

		EXPECT_EQ(database._version, "1.0");
		ASSERT_EQ(database._messages.size(), 1u);
		const DbcMessage & message = database._messages[0];
		EXPECT_EQ(message._id, 256u);
		EXPECT_FALSE(message.isExtendedCanId());
		EXPECT_EQ(message._name, "Engine");
		EXPECT_EQ(message._size_byte, 8u);
		EXPECT_EQ(message._transmitter, "Ecu");
		ASSERT_EQ(message._signals.size(), 2u);

		const DbcSignal & speed = message._signals[0];
		EXPECT_EQ(speed._name, "Speed");
		EXPECT_EQ(speed._startBit, 0u);
		EXPECT_EQ(speed._size_bit, 16u);
		EXPECT_FALSE(speed._isBigEndian);
		EXPECT_FALSE(speed._isSigned);
		EXPECT_DOUBLE_EQ(speed._factor, 0.125);
		EXPECT_DOUBLE_EQ(speed._offset, 0.0);
		EXPECT_DOUBLE_EQ(speed._minimum, 0.0);
		EXPECT_DOUBLE_EQ(speed._maximum, 8031.875);
		EXPECT_EQ(speed._unit, "rpm");

		const DbcSignal & temperature = message._signals[1];
		EXPECT_EQ(temperature._startBit, 23u);
		EXPECT_TRUE(temperature._isBigEndian);
		EXPECT_TRUE(temperature._isSigned);
		EXPECT_DOUBLE_EQ(temperature._offset, -40.0);
		EXPECT_DOUBLE_EQ(temperature._minimum, -40.0);
	}

	TEST(DbcParserTest, readsExtendedCanId)
	{
		// Bit 31 marks an extended id: 0x98FEF1FE = 0x18FEF1FE extended
		const DbcDatabase database = parseDbc(Header + "BO_ 2566844926 Vehicle: 8 Ecu\n");

		ASSERT_EQ(database._messages.size(), 1u);
		EXPECT_TRUE(database._messages[0].isExtendedCanId());
		EXPECT_EQ(database._messages[0].extendedCanId(), 0x18FEF1FEu);
	}

	TEST(DbcParserTest, readsMultiplexing)
	{
		const DbcDatabase database = parseDbc(Header +
			"BO_ 1 Multiplexed: 8 Ecu\n"
			" SG_ Switch M : 0|8@1+ (1,0) [0|0] \"\" Tester\n"
			" SG_ Value m3 : 8|8@1+ (1,0) [0|0] \"\" Tester\n");

		ASSERT_EQ(database._messages.size(), 1u);
		ASSERT_EQ(database._messages[0]._signals.size(), 2u);
		const DbcSignal & multiplexor = database._messages[0]._signals[0];
		const DbcSignal & value = database._messages[0]._signals[1];
		EXPECT_TRUE(multiplexor._multiplexorIndicators.testFlag(DbcMultiplexorIndicator::Multiplexor));
		EXPECT_FALSE(multiplexor._multiplexorIndicators.testFlag(DbcMultiplexorIndicator::MultiplexedSignal));
		EXPECT_TRUE(value._multiplexorIndicators.testFlag(DbcMultiplexorIndicator::MultiplexedSignal));
		EXPECT_EQ(value._multiplexorSwitchValue, 3u);
	}

	TEST(DbcParserTest, readsValueDescriptions)
	{
		const DbcDatabase database = parseDbc(Header +
			"BO_ 256 Engine: 8 Ecu\n"
			" SG_ State : 0|8@1+ (1,0) [0|0] \"\" Tester\n\n"
			"VAL_ 256 State 1 \"On\" 255 \"SNA\" ;\n");

		ASSERT_EQ(database._signalValueDescriptions.size(), 1u);
		const DbcSignalValueDescriptions & descriptions = database._signalValueDescriptions[0];
		EXPECT_EQ(descriptions._messageId, 256u);
		EXPECT_EQ(descriptions._signalName, "State");
		ASSERT_EQ(descriptions._descriptions.size(), 2u);
		EXPECT_DOUBLE_EQ(descriptions._descriptions[1]._value, 255.0);
		EXPECT_EQ(descriptions._descriptions[1]._description, "SNA");
	}

	TEST(DbcParserTest, throwsOnInvalidSignal)
	{
		// The byte order is missing.
		EXPECT_THROW(parseDbc(Header +
			"BO_ 256 Engine: 8 Ecu\n"
			" SG_ Speed : 0|16 (1,0) [0|0] \"rpm\" Tester\n"), FormatException);
	}

}
