#include "SingleFileLogPolicy.h"

#include <fstream>
#include <utility>

SingleFileLogPolicy::SingleFileLogPolicy(std::filesystem::path directory)
    : directory_(std::move(directory)) {}

bool SingleFileLogPolicy::Write(LogCategory, std::string_view record) const {
	std::ofstream output(directory_ / "game.log", std::ios::app);
	if (!output) return false;
	output << record;
	output.close();
	return static_cast<bool>(output);
}
