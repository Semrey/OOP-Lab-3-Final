#ifndef GAME_ABILITY_STATE_H_
#define GAME_ABILITY_STATE_H_

enum class AbilityKind { kRoundHit = 0, kRangeHit = 1, kHeal = 2, kTeleportation = 3 };

struct AbilityState {
	AbilityKind kind;
	int parameter;
	bool operator==(const AbilityState&) const = default;
};

#endif  // GAME_ABILITY_STATE_H_
