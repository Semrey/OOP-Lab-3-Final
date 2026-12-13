#ifndef GAME_SPLIT_FILE_LOG_POLICY_H_
#define GAME_SPLIT_FILE_LOG_POLICY_H_

#include <filesystem>
#include <string_view>

#include "ILogger.h"

class SplitFileLogPolicy {
 public:
	explicit SplitFileLogPolicy(std::filesystem::path directory = {});
	bool Write(LogCategory category, std::string_view record) const;

 private:
	std::filesystem::path directory_;
};

#endif  // GAME_SPLIT_FILE_LOG_POLICY_H_
