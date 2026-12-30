#pragma once

#include <string>

namespace CodeGenerator::Core::Log
{
	class LogHandler
	{
	public:
		virtual ~LogHandler() = default;

		virtual void log(const std::string & message) = 0;
		virtual void logInfo(const std::string & message) = 0;
		virtual void logWarning(const std::string & message) = 0;
		virtual void logError(const std::string & message) = 0;

		static std::string boolToString(bool value);
		static std::string doubleToString(double value, int precision = 2);
		/** "min - max" or just one value if both are equal. */
		static std::string rangeToString(const std::string & min, const std::string & max);
	protected:
		static inline const std::string ErrorPrefix = "[ERROR] ";
		static inline const std::string InfoPrefix = "[INFO] ";
		static inline const std::string WarningPrefix = "[WARNING] ";
	};
}
