#ifndef GAME_DIFFICULTY_SETTINGS_H_
#define GAME_DIFFICULTY_SETTINGS_H_

#include <bitset>
#include "DifficultyState.h"

enum class Modifier { kOneAbility, kRandomStatus, kKeepStatuses, kNoUpgrades };

class DifficultySettings {
 public:
	static constexpr int kModifierCount = static_cast<int>(Modifier::kNoUpgrades) + 1;
	static constexpr int kMaxRankBonus = 3;
	static constexpr int kDifficultyCount = kMaxRankBonus + 1;
	DifficultySettings() = default;
	explicit DifficultySettings(int enemy_rank_bonus);
	explicit DifficultySettings(const DifficultyState& state);
	DifficultyState GetState() const;
	bool Has(Modifier modifier) const;
	int GetEnemyRankBonus() const;

 private:
	int enemy_rank_bonus_ = 0;
	std::bitset<kModifierCount> modifiers_;
};

#endif  // GAME_DIFFICULTY_SETTINGS_H_
