#ifndef GAME_SAVE_MANAGER_H_
#define GAME_SAVE_MANAGER_H_

#include <filesystem>
#include <iosfwd>
#include <random>
#include <vector>

#include "FixedLevelGenerator.h"
#include "IGame.h"

class SaveManager {
 public:
	explicit SaveManager(std::filesystem::path path = "save.txt");
	void Save(const IGame& game) const;
	// The caller owns the returned game.
	IGame* Load(bool* legacy_save = nullptr) const;

 private:
	void Check(std::istream& input, const char* expected) const;
	template <typename T> void Read(std::istream& input, T& value) const;
	void Read(std::istream& input, bool& value) const;
	void Read(std::istream& input, CampaignMode& value) const;
	void Read(std::istream& input, GamePhase& value) const;
	void Read(std::istream& input, AbilityKind& value) const;
	void Read(std::istream& input, StatusKind& value) const;
	template <typename... Values> void Read(std::istream& input, Values&... values) const;
	template <typename... Values> void Write(std::ostream& output, Values... values) const;
	std::size_t ReadCount(std::istream& input, std::size_t maximum) const;
	std::mt19937 ReadRandomState(std::istream& input) const;

	void WriteStatuses(std::ostream& output, const std::vector<StatusState>& states) const;
	std::vector<StatusState> ReadStatuses(std::istream& input, std::size_t maximum) const;
	void WriteRobot(std::ostream& output, const RobotState& robot) const;
	RobotState ReadRobot(std::istream& input) const;
	void WriteLevel(std::ostream& output, const LevelState& level) const;
	LevelState ReadLevel(std::istream& input) const;
	void WriteDefinitions(std::ostream& output, const IGame& game) const;
	std::vector<FixedLevelGenerator::MapDefinition> ReadDefinitions(std::istream& input) const;
	std::size_t GetArea(int width, int height) const;

	std::filesystem::path path_;
};

#endif  // GAME_SAVE_MANAGER_H_
