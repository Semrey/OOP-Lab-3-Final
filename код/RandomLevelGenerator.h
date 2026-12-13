#ifndef GAME_RANDOM_LEVEL_GENERATOR_H_
#define GAME_RANDOM_LEVEL_GENERATOR_H_

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include "CampaignMode.h"
#include "Level.h"
#include "StatusFactory.h"

template <std::uint64_t N>
class RandomLevelGenerator {
 public:
	static constexpr CampaignMode kMode = N == 0 ? CampaignMode::kEndless : CampaignMode::kRandom;
	static constexpr int kWidth = 15;
	static constexpr int kHeight = 10;
	static constexpr int kEnemies = 5;
	static constexpr int kAllies = 3;
	static constexpr int kStatusGrowth = 5;
	static constexpr int kStatusGrowthLimit = 90;
	std::uint64_t GetLevelLimit() const;
	bool HasNext(std::uint64_t current) const;
	void ValidateTerrain(const LevelState& level, std::uint64_t number) const;

	Level* CreateFirst(AbilityKind ability) const;

	Level* CreateNext(std::uint64_t number, Level& previous, bool keep_statuses) const;

};

using EndlessLevelGenerator = RandomLevelGenerator<0>;

#include "RandomLevelGenerator.tpp"

#endif  // GAME_RANDOM_LEVEL_GENERATOR_H_
