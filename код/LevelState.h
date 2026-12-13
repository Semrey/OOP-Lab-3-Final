#ifndef GAME_LEVEL_STATE_H_
#define GAME_LEVEL_STATE_H_

#include <vector>

#include "CellState.h"
#include "RobotState.h"

struct LevelState {
	int width, height, turn, initial_status_cells;
	std::vector<CellState> cells;
	std::vector<RobotState> robots;
	bool operator==(const LevelState&) const = default;
};

#endif  // GAME_LEVEL_STATE_H_
