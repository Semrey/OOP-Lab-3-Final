#ifndef GAME_DIFFICULTY_STATE_H_
#define GAME_DIFFICULTY_STATE_H_

struct DifficultyState {
	int enemy_rank_bonus;
	unsigned modifier_mask;
	bool operator==(const DifficultyState&) const = default;
};

#endif  // GAME_DIFFICULTY_STATE_H_
