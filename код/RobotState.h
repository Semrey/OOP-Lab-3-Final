#ifndef GAME_ROBOT_STATE_H_
#define GAME_ROBOT_STATE_H_

#include <optional>
#include <vector>

#include "AbilityState.h"
#include "InventoryState.h"
#include "StatusState.h"

struct RobotState {
	int max_health, max_energy, health, attack, energy;
	int experience, experience_to_rank, kill_experience;
	bool alive, is_friend, is_player;
	int rank, x, y, speed, steps_left, vision, pending_rank_ups;
	int attack_bonus, attack_boost_turns;
	std::vector<AbilityState> abilities;
	std::vector<StatusState> statuses;
	std::optional<InventoryState> inventory;
	bool operator==(const RobotState&) const = default;
};

#endif  // GAME_ROBOT_STATE_H_
