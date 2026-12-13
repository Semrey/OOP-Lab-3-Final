#include "DifficultySettings.h"

#include <algorithm>
#include <array>
#include <stdexcept>

#include "RandomGenerator.h"

DifficultySettings::DifficultySettings(int enemy_rank_bonus)
    : enemy_rank_bonus_(std::clamp(enemy_rank_bonus, 0, kMaxRankBonus)) {
	if (enemy_rank_bonus_ == 0) return;
	if (enemy_rank_bonus_ == kMaxRankBonus) {
		modifiers_.set();
		return;
	}
	std::array<Modifier, kModifierCount> order{Modifier::kOneAbility, Modifier::kRandomStatus,
	                                        Modifier::kKeepStatuses, Modifier::kNoUpgrades};
	RandomGenerator::Shuffle(order.begin(), order.end());
	for (int i = 0; i < enemy_rank_bonus_; ++i) modifiers_.set(static_cast<std::size_t>(order[i]));
}

DifficultySettings::DifficultySettings(const DifficultyState& state)
    : enemy_rank_bonus_(state.enemy_rank_bonus), modifiers_(state.modifier_mask) {
	constexpr unsigned kModifierMask = (1u << kModifierCount) - 1;
	const int expected_count = enemy_rank_bonus_ == kMaxRankBonus ? kModifierCount : enemy_rank_bonus_;
	if (enemy_rank_bonus_ < 0 || enemy_rank_bonus_ > kMaxRankBonus ||
	    state.modifier_mask > kModifierMask || modifiers_.count() != static_cast<std::size_t>(expected_count)) {
		throw std::invalid_argument("Недопустимое состояние сложности");
	}
}

DifficultyState DifficultySettings::GetState() const {
	return {enemy_rank_bonus_, static_cast<unsigned>(modifiers_.to_ulong())};
}

bool DifficultySettings::Has(Modifier modifier) const {
	return modifiers_.test(static_cast<std::size_t>(modifier));
}

int DifficultySettings::GetEnemyRankBonus() const { return enemy_rank_bonus_; }
