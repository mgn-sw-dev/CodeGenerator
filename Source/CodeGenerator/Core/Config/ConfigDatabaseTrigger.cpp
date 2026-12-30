
#include <CodeGenerator/Core/Config/ConfigDatabaseTrigger.h>

namespace CodeGenerator::Core::Config
{
	void Trigger::clear()
	{
		this->_bus.clear();
		this->_messageId = 0;
		this->_signals.clear();
		this->_triggerValue = 0;
		this->_triggerValueOffset = 0;
		this->_triggerValueSize = 0;
		this->_type = TriggerType::Unknown;
	}

	std::string Trigger::getTriggerTypeAsString() const
	{
		std::string result;
		switch (this->_type)
		{
		case TriggerType::VoiceToCanButton:
			result = "Voice2CanButton";
			break;
		case TriggerType::MessageIdPrefixPartialMatch:
			result = "MessageIdPrefixPartialMatch";
			break;
		case TriggerType::MessagePayloadPartialMatch:
			result = "MessagePayloadPartialMatch";
			break;
		case TriggerType::MessageDtcRotmeldungMatch:
			result = "MessagePegasusDtcRotmeldungMatch";
			break;
		case TriggerType::Unknown:
		default:
			result = "Unknown";
			break;
		}
		return result;
	}

	bool Trigger::isValid() const
	{
		bool result = false;
		switch (this->_type)
		{
		case TriggerType::VoiceToCanButton:
			result = true;
			break;
		case TriggerType::MessageIdPrefixPartialMatch:
			result = this->_bus.size() > 0 && this->_messageId > 0;
			break;
		case TriggerType::MessagePayloadPartialMatch:
		case TriggerType::MessageDtcRotmeldungMatch:
			result = this->_bus.size() > 0 &&
					this->_messageId > 0 &&
					this->_triggerValue > 0 &&
					this->_triggerValueSize > 0;
			break;
		case TriggerType::Unknown:
		default:
			break;
		}
		return result;
	}

	void Trigger::setTriggerType(const TriggerType type)
	{
		this->_type = type;
	}

	void Trigger::setTriggerType(const std::string & typeString)
	{
		TriggerType type;
		if (typeString == "Voice2CanButton")
		{
			type = TriggerType::VoiceToCanButton;
		}
		else if (typeString == "MessageIdPrefixPartialMatch")
		{
			type = TriggerType::MessageIdPrefixPartialMatch;
		}
		else if (typeString == "MessagePayloadPartialMatch")
		{
			type = TriggerType::MessagePayloadPartialMatch;
		}
		else if (typeString == "MessagePegasusDtcRotmeldungMatch")
		{
			type = TriggerType::MessageDtcRotmeldungMatch;
		}
		else
		{
			type = TriggerType::Unknown;
		}
		this->setTriggerType(type);
	}
}
