#ifndef GAME_GAME_STATE_H_
#define GAME_GAME_STATE_H_

#include <cstdint>

#include "CampaignMode.h"
#include "DifficultyState.h"

enum class GamePhase {
	kBeginTurn, kPlayerActions, kEndPlayerTurn, kRankChoice,
	kOtherRobots, kNextLevel, kVictory, kDefeat
};

struct GameState {
	CampaignMode mode;
	std::uint64_t level_number, level_limit;
	GamePhase phase;
	bool ability_used;
	DifficultyState difficulty;
	bool operator==(const GameState&) const = default;
};

#endif  // GAME_GAME_STATE_H_
