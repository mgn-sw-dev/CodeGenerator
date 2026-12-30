#include <CodeGenerator/Core/Database/VmmSignalCheck.h>
#include <VmmParser/Dbc/DbcParser.h>
#include <gtest/gtest.h>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

using namespace CodeGenerator::Core::Config;
using namespace CodeGenerator::Core::Database;
using namespace VmmParser::Dbc;
using namespace std;

namespace CodeGeneratorTest::Core::Database
{
	static const string BusName = "VehicleCan";
	static const string FirstDbc = "First";
	static const string SecondDbc = "Second";

	/** Dbc with the message Data (id 256) and the given signals. */
	static CanDatabase createDatabase(const string & name, const string & signalLines)
	{
		istringstream input("VERSION \"\"\n\nNS_ :\n\nBS_:\n\nBU_: Ecu\n\nBO_ 256 Data: 8 Ecu\n" + signalLines);
		DbcParser parser(&input);
		CanDatabase result;
		result._name = name;
		parser.parse(result._dbcDatabase);
		return result;
	}

	/** Line of an unsigned little endian signal. */
	static string createSignalLine(const string & name, uint32_t startBit, uint32_t size_bit, const string & factor = "1")
	{
		return " SG_ " + name + " : " + to_string(startBit) + "|" + to_string(size_bit) + "@1+ (" + factor + ",0) [0|0] \"\" Ecu\n";
	}

	/** Signal of the message Data in the first dbc. */
	static SelectedSignal selectSignal(const string & signalName)
	{
		SelectedSignal result;
		result._busName = BusName;
		result._frameId = 256;
		result._frameName = "Data";
		result._signalName = signalName;
		result._signalType = SelectedSignalType::Can;
		result._vmmName = FirstDbc;
		return result;
	}

	/** Bus with both dbcs. */
	static CanBusObject createBus()
	{
		CanBusObject result;
		result._name = BusName;
		result._dbcNames = { FirstDbc, SecondDbc };
		return result;
	}

	TEST(VmmSignalCheckTest, separatesFoundAndMissingSignals)
	{
		const vector<CanDatabase> databases = { createDatabase(FirstDbc, createSignalLine("Speed", 0, 16)) };
		VmmSignalCheck check;
		// Names are case sensitive.
		check.checkCanSignals({ selectSignal("Speed"), selectSignal("speed") }, databases);

		ASSERT_EQ(check._foundSignals.size(), 1u);
		EXPECT_EQ(check._foundSignals[0]._signalName, "Speed");
		EXPECT_TRUE(check.hasMissingSignals());
		ASSERT_EQ(check._missingSignals.size(), 1u);
		EXPECT_EQ(check._missingSignals[0]._signal._signalName, "speed");
	}

	TEST(VmmSignalCheckTest, findsOverlappingSignals)
	{
		const vector<CanDatabase> databases = { createDatabase(FirstDbc,
			createSignalLine("Speed", 0, 16) + createSignalLine("Overlapping", 15, 2) + createSignalLine("Separate", 17, 8)) };
		VmmSignalCheck check;
		check.checkCanSignals({ selectSignal("Speed"), selectSignal("Overlapping"), selectSignal("Separate") }, databases);
		ASSERT_EQ(check._foundSignals.size(), 3u);
		check.checkCanSignalOverlaps(databases);

		ASSERT_EQ(check._foundSignals.size(), 1u);
		EXPECT_EQ(check._foundSignals[0]._signalName, "Separate");
		EXPECT_EQ(check._missingSignals.size(), 2u);
	}

	TEST(VmmSignalCheckTest, allowsOverlapOfDifferentMultiplexedSignals)
	{
		const vector<CanDatabase> databases = { createDatabase(FirstDbc, createSignalLine("Switch M", 0, 8)
			+ createSignalLine("First m1", 8, 8) + createSignalLine("Second m2", 8, 8)) };
		VmmSignalCheck check;
		check.checkCanSignals({ selectSignal("First"), selectSignal("Second") }, databases);
		check.checkCanSignalOverlaps(databases);

		EXPECT_EQ(check._foundSignals.size(), 2u);
		EXPECT_FALSE(check.hasMissingSignals());
	}

	TEST(VmmSignalCheckTest, rejectsSignalDefinedDifferentlyInOtherDbc)
	{
		const vector<CanDatabase> databases = { createDatabase(FirstDbc, createSignalLine("Speed", 0, 16, "1")),
			createDatabase(SecondDbc, createSignalLine("Speed", 0, 16, "0.5")) };
		VmmSignalCheck check;
		check.checkCanSignals({ selectSignal("Speed") }, databases);
		check.checkCanMessageDeviations({ createBus() }, databases, false);

		EXPECT_TRUE(check._foundSignals.empty());
		EXPECT_EQ(check._missingSignals.size(), 1u);
	}

	TEST(VmmSignalCheckTest, acceptsSignalDefinedDifferentlyInOtherDbc)
	{
		const vector<CanDatabase> databases = { createDatabase(FirstDbc, createSignalLine("Speed", 0, 16, "1")),
			createDatabase(SecondDbc, createSignalLine("Speed", 0, 16, "0.5")) };
		VmmSignalCheck check;
		check.checkCanSignals({ selectSignal("Speed") }, databases);
		check.checkCanMessageDeviations({ createBus() }, databases, true);

		EXPECT_EQ(check._foundSignals.size(), 1u);
		EXPECT_FALSE(check.hasMissingSignals());
		ASSERT_EQ(check._messageDeviations.size(), 1u);
		EXPECT_EQ(check._messageDeviations[0]._messageName, "Data");
	}

	TEST(VmmSignalCheckTest, splitsArrayAccess)
	{
		string arrayName;
		uint32_t index = 0;
		EXPECT_TRUE(VmmSignalCheck::toArrayAccess("Values[3]", arrayName, index));
		EXPECT_EQ(arrayName, "Values");
		EXPECT_EQ(index, 3u);
		EXPECT_FALSE(VmmSignalCheck::toArrayAccess("Value", arrayName, index));
	}

}
