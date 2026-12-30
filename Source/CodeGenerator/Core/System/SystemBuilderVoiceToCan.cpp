#include <CodeGenerator/Core/System/SystemBuilderCan.h>
#include <CodeGenerator/Core/System/SystemBuilderVoiceToCan.h>
#include <stdexcept>

using namespace CodeGenerator::Core::Config;
using namespace std;

namespace CodeGenerator::Core::System
{
	SystemBuilderVoiceToCan::SystemBuilderVoiceToCan()
		: SystemBuilderBase()
	{
	}

	void SystemBuilderVoiceToCan::build(const ConfigDatabase & configDatabase, GeneratorSystem & system) const
	{
		system._voiceToCan.reset();
		if (configDatabase._canObject.has_value())
		{
			for (const CanBusObject & canBus : configDatabase._canObject->_busses)
			{
				if (canBus._type == CanBusType::VoiceToCan)
				{
					if (system._voiceToCan.has_value())
					{
						throw runtime_error("SystemBuilderVoiceToCan::build: " + canBus._name
							+ ": only one bus of type VoiceToCan is supported");
					}
					if (canBus._voiceToCanVariant == VoiceToCanVariant::V1)
					{
						this->logInfo("Build VoiceToCan Variant V1");
					}
					else
					{
						this->logInfo("Build VoiceToCan Variant V2");
					}
					VoiceToCanSetup voiceToCan(canBus._voiceToCanVariant);
					voiceToCan._busIndex = SystemBuilderCan::findBusIndex(system._canBusses, canBus._name);
					voiceToCan._version = canBus._voiceToCanVersion;
					system._voiceToCan = voiceToCan;
				}
			}
		}
	}
}
