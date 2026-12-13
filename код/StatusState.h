#ifndef GAME_STATUS_STATE_H_
#define GAME_STATUS_STATE_H_

enum class StatusKind {
	kBurn = 0, kSlow = 1, kOverload = 2, kShield = 3,
	kMedkit = 4, kEnergyCell = 5, kAttackBoost = 6
};

inline constexpr int kStatusKindCount = static_cast<int>(StatusKind::kAttackBoost) + 1;

struct StatusState {
	StatusKind kind;
	int remaining;
	int damage = 0;
	bool flag = false;
	bool operator==(const StatusState&) const = default;
};

#endif  // GAME_STATUS_STATE_H_
