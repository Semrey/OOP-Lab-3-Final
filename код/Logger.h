#ifndef GAME_LOGGER_H_
#define GAME_LOGGER_H_

#include <array>
#include <string>
#include <utility>

#include "ILogger.h"

template <typename Policy>
class Logger final : public ILogger {
 public:
	explicit Logger(Policy policy = Policy{});
	bool IsEnabled(LogCategory category) const noexcept override;
	void SetEnabled(LogCategory category, bool enabled) noexcept override;
	void Write(LogCategory category, std::string_view message) noexcept override;
	void MarkError() noexcept override;
	bool HasError() const noexcept override;

 private:
	Policy policy_;
	std::array<bool, kLogCategoryCount> enabled_;
	bool has_error_ = false;
};

#include "Logger.tpp"

#endif  // GAME_LOGGER_H_
