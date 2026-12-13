#ifndef GAME_FIXED_LEVEL_GENERATOR_H_
#define GAME_FIXED_LEVEL_GENERATOR_H_

#include <cstdint>
#include <istream>
#include <utility>
#include <vector>

#include "CampaignMode.h"
#include "Level.h"
#include "StatusFactory.h"

class FixedLevelGenerator {
 public:
	static constexpr int kMaxLevels = 100;
	explicit FixedLevelGenerator(const char* path);
	bool HasNext(std::uint64_t current) const;
	Level* CreateFirst(AbilityKind ability) const;
	Level* CreateNext(std::uint64_t number, Level& previous, bool keep_statuses) const;

	struct CellDefinition {
		char terrain;
		std::vector<StatusKind> statuses;
	};
	struct RobotDefinition {
		int x;
		int y;
		int rank;
		bool ally;
		AbilityKind ability;
	};
	struct MapDefinition {
		int width;
		int height;
		int player_x;
		int player_y;
		std::vector<CellDefinition> cells;
		std::vector<RobotDefinition> robots;
	};

	static constexpr CampaignMode kMode = CampaignMode::kFixed;
	explicit FixedLevelGenerator(std::vector<MapDefinition> maps);
	const std::vector<MapDefinition>& GetDefinitions() const;
	void ValidateTerrain(const LevelState& level, std::uint64_t number) const;
	std::uint64_t GetLevelLimit() const;

 private:
	void ValidateMap(const MapDefinition& map) const;
	MapDefinition ReadMap(std::istream& input) const;
	StatusKind ReadStatus(std::istream& input) const;
	AbilityKind ReadAbility(std::istream& input) const;
	std::vector<MapDefinition> maps_;
};

#endif  // GAME_FIXED_LEVEL_GENERATOR_H_
