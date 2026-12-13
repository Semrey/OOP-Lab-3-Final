#ifndef GAME_I_LOGGER_H_
#define GAME_I_LOGGER_H_

#include <string_view>

enum class LogCategory { kProgramInfo, kGameInfo, kProgramError, kGameError };

inline constexpr int kLogCategoryCount = static_cast<int>(LogCategory::kGameError) + 1;

class ILogger {
 public:
	virtual ~ILogger() = default;
	virtual bool IsEnabled(LogCategory category) const noexcept = 0;
	virtual void SetEnabled(LogCategory category, bool enabled) noexcept = 0;
	virtual void Write(LogCategory category, std::string_view message) noexcept = 0;
	virtual void MarkError() noexcept = 0;
	virtual bool HasError() const noexcept = 0;
};

#endif  // GAME_I_LOGGER_H_
