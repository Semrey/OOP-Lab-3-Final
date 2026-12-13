template <typename Policy>
Logger<Policy>::Logger(Policy policy) : policy_(std::move(policy)) { enabled_.fill(true); }

template <typename Policy>
bool Logger<Policy>::IsEnabled(LogCategory category) const noexcept {
	const auto index = static_cast<std::size_t>(category);
	return index < enabled_.size() && enabled_[index];
}

template <typename Policy>
void Logger<Policy>::SetEnabled(LogCategory category, bool enabled) noexcept {
	const auto index = static_cast<std::size_t>(category);
	if (index < enabled_.size()) enabled_[index] = enabled;
}

template <typename Policy>
void Logger<Policy>::Write(LogCategory category, std::string_view message) noexcept {
	if (!IsEnabled(category)) return;
	try {
		constexpr const char* categories[] = {"PROGRAM_INFO", "GAME_INFO", "PROGRAM_ERROR", "GAME_ERROR"};
		std::string record = "[";
		record += categories[static_cast<std::size_t>(category)];
		record += "] ";
		record += message;
		record += '\n';
		if (!policy_.Write(category, record)) MarkError();
	} catch (...) {
		MarkError();
	}
}

template <typename Policy>
void Logger<Policy>::MarkError() noexcept { has_error_ = true; }

template <typename Policy>
bool Logger<Policy>::HasError() const noexcept { return has_error_; }
