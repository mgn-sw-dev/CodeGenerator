#pragma once

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace CodeGenerator::Core::Config
{
	enum class TriggerType : uint8_t
	{
		Unknown                     = 0,
		VoiceToCanButton            = 1,
		MessageIdPrefixPartialMatch = 2,
		MessagePayloadPartialMatch  = 3,
		MessageDtcRotmeldungMatch   = 4,
	};

	/** Signal of a trigger, its message is given either by id or by name. */
	struct CanTriggerSignal
	{
		std::string _bus;
		std::string _dbcName;
		/** Without the extended flag. */
		std::optional<uint32_t> _messageId;
		std::optional<std::string> _messageName;
		std::string _signalName;
	};

	class Trigger
	{
	public:
		std::string _bus;
		uint32_t _messageId = 0;
		std::vector<CanTriggerSignal> _signals;
		uint32_t _triggerValue = 0;
		uint32_t _triggerValueOffset = 0;
		uint32_t _triggerValueSize = 0;
		TriggerType _type = TriggerType::Unknown;

		Trigger() = default;
		/** */
		void clear();
		/** @return Event type as in the config. */
		std::string getTriggerTypeAsString() const;
		/** */
		bool isValid() const;
		/** */
		void setTriggerType(const TriggerType type);
		/** */
		void setTriggerType(const std::string & typeString);
	};

}
