#include "SplitFileLogPolicy.h"

#include <fstream>
#include <utility>

SplitFileLogPolicy::SplitFileLogPolicy(std::filesystem::path directory)
    : directory_(std::move(directory)) {}

bool SplitFileLogPolicy::Write(LogCategory category, std::string_view record) const {
	const bool is_error = category == LogCategory::kProgramError ||
	                      category == LogCategory::kGameError;
	std::ofstream output(directory_ / (is_error ? "errors.log" : "info.log"), std::ios::app);
	if (!output) return false;
	output << record;
	output.close();
	return static_cast<bool>(output);
}
