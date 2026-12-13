#ifndef GAME_LOG_MESSAGE_H_
#define GAME_LOG_MESSAGE_H_

#include <sstream>

#include "ILogger.h"

class LogMessage {
 public:
	template <typename... Parts>
	static void Write(ILogger* logger, LogCategory category, const Parts&... parts) noexcept;
};

template <typename... Parts>
void LogMessage::Write(ILogger* logger, LogCategory category, const Parts&... parts) noexcept {
	if (!logger || !logger->IsEnabled(category)) return;
	try {
		std::ostringstream message;
		message.exceptions(std::ios::badbit | std::ios::failbit);
		(message << ... << parts);
		logger->Write(category, message.view());
	} catch (...) {
		logger->MarkError();
	}
}

#endif  // GAME_LOG_MESSAGE_H_
