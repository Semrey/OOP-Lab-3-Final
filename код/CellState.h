#ifndef GAME_CELL_STATE_H_
#define GAME_CELL_STATE_H_

#include <vector>

#include "StatusState.h"

struct CellState {
	bool passable;
	int difficulty;
	bool discovered;
	std::vector<StatusState> statuses;
	bool operator==(const CellState&) const = default;
};

#endif  // GAME_CELL_STATE_H_
