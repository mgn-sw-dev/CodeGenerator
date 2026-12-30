#include <VmmParser/Common/FileException.h>
#include <VmmParser/Ldf/LdfParser.h>
#include <gtest/gtest.h>
#include <sstream>
#include <string>
#include <variant>

using namespace VmmParser::Common;
using namespace VmmParser::Ldf;
using namespace std;

namespace VmmParserTest::Ldf
{
	/** Parses an ldf given as text. */
	static LdfDatabase parseLdf(const string & text, const LdfModes & ldfModes = LdfModes())
	{
		istringstream input(text);
		LdfParser parser(&input);
		parser.setLdfModes(ldfModes);
		LdfDatabase result;
		parser.parse(result);
		return result;
	}

	/** Complete ldf with two signals in one frame.
	 *  @param subscriber of the first signal with leading comma, may be empty.
	 *  @param maximum of the encoding of the first signal. */
	static string createLdf(const string & subscriber, const string & maximum)
	{
		return "LIN_description_file;\n"
			"LIN_protocol_version = \"2.1\";\n"
			"LIN_language_version = \"2.1\";\n"
			"LIN_speed = 19.2 kbps;\n"
			"Nodes {\n"
			"	Master: Gateway, 5 ms, 0.1 ms;\n"
			"	Slaves: Sensor;\n"
			"}\n"
			"Signals {\n"
			"	Pressure: 12, 0, Sensor" + subscriber + ";\n"
			"	State: 2, 3, Sensor, Gateway;\n"
			"}\n"
			"Frames {\n"
			"	SensorData: 16, Sensor, 2 {\n"
			"		Pressure, 0;\n"
			"		State, 12;\n"
			"	}\n"
			"}\n"
			"Node_attributes {\n"
			"	Sensor {\n"
			"		LIN_protocol = \"2.1\";\n"
			"		configured_NAD = 1;\n"
			"		initial_NAD = 1;\n"
			"		product_id = 1, 2, 3;\n"
			"		response_error = State;\n"
			"		P2_min = 50 ms;\n"
			"		ST_min = 0 ms;\n"
			"		configurable_frames {\n"
			"			SensorData;\n"
			"		}\n"
			"	}\n"
			"}\n"
			"Schedule_tables {\n"
			"	Normal {\n"
			"		SensorData delay 10 ms;\n"
			"	}\n"
			"}\n"
			"Signal_encoding_types {\n"
			"	PressureEncoding {\n"
			"		physical_value, 0, " + maximum + ", 0.5, -10, \"kPa\";\n"
			"	}\n"
			"}\n"
			"Signal_representation {\n"
			"	PressureEncoding: Pressure;\n"
			"}\n";
	}

	static const string Subscriber = ", Gateway";
	static const string MaximumUInt16 = "4000";
	static const string MaximumUInt32 = "70000";

	TEST(LdfParserTest, readsFrameWithSignals)
	{
		const LdfDatabase database = parseLdf(createLdf(Subscriber, MaximumUInt16));

		EXPECT_DOUBLE_EQ(database._speed_kBit_per_s, 19.2);
		EXPECT_EQ(database._masterNode._name, "Gateway");
		ASSERT_EQ(database._slaveNodes.size(), 1u);
		EXPECT_EQ(database._slaveNodes[0], "Sensor");
		ASSERT_EQ(database._signals.size(), 2u);
		EXPECT_EQ(database._signals[0]._name, "Pressure");
		EXPECT_EQ(database._signals[0]._bitSize, 12);
		ASSERT_TRUE(holds_alternative<LinScalarSignal>(database._signals[1]._value));
		EXPECT_EQ(get<LinScalarSignal>(database._signals[1]._value)._initValue, 3);

		ASSERT_EQ(database._frames.size(), 1u);
		const LinFrame & frame = database._frames[0];
		EXPECT_EQ(frame._name, "SensorData");
		EXPECT_EQ(frame._id, 16);
		EXPECT_EQ(frame._byteSize, 2);
		EXPECT_EQ(frame._publishedBy, "Sensor");
		ASSERT_EQ(frame._signals.size(), 2u);
		EXPECT_EQ(frame._signals[1]._name, "State");
		EXPECT_EQ(frame._signals[1]._offset, 12);
	}

	TEST(LdfParserTest, readsPhysicalValueOfSignal)
	{
		const LdfDatabase database = parseLdf(createLdf(Subscriber, MaximumUInt16));

		ASSERT_EQ(database._signalRepresentations.size(), 1u);
		EXPECT_EQ(database._signalRepresentations[0]._encodingType, "PressureEncoding");
		ASSERT_EQ(database._signalRepresentations[0]._signals.size(), 1u);
		EXPECT_EQ(database._signalRepresentations[0]._signals[0], "Pressure");
		ASSERT_EQ(database._signalEncodingTypes.size(), 1u);
		ASSERT_EQ(database._signalEncodingTypes[0]._values.size(), 1u);
		ASSERT_TRUE(holds_alternative<LinPhysicalValue>(database._signalEncodingTypes[0]._values[0]));
		const LinPhysicalValue & value = get<LinPhysicalValue>(database._signalEncodingTypes[0]._values[0]);
		EXPECT_EQ(value._minValue, 0u);
		EXPECT_EQ(value._maxValue, 4000u);
		EXPECT_DOUBLE_EQ(value._scale, 0.5);
		EXPECT_DOUBLE_EQ(value._offset, -10.0);
		EXPECT_EQ(value._textInfo, "kPa");
	}

	TEST(LdfParserTest, acceptsSignalWithoutSubscriberOnlyIfAllowed)
	{
		const string text = createLdf("", MaximumUInt16);
		LdfModes ldfModes;
		EXPECT_THROW(parseLdf(text, ldfModes), FormatException);
		ldfModes._allowSignalWithoutSubscriber = true;
		EXPECT_EQ(parseLdf(text, ldfModes)._signals.size(), 2u);
	}

	TEST(LdfParserTest, acceptsEncodingWith32BitOnlyIfAllowed)
	{
		const string text = createLdf(Subscriber, MaximumUInt32);
		LdfModes ldfModes;
		EXPECT_THROW(parseLdf(text, ldfModes), FormatException);
		ldfModes._allowSignalEncodingType32 = true;
		const LdfDatabase database = parseLdf(text, ldfModes);
		ASSERT_EQ(database._signalEncodingTypes.size(), 1u);
		EXPECT_EQ(get<LinPhysicalValue>(database._signalEncodingTypes[0]._values.at(0))._maxValue, 70000u);
	}

}
