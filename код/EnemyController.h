#ifndef GAME_ENEMY_CONTROLLER_H_
#define GAME_ENEMY_CONTROLLER_H_

#include <vector>

#include "MoveControl.h"
#include "Robot.h"

class EnemyController {
 public:
	EnemyController(Robot*& player, std::vector<Robot*>& robots, MoveControl& move_control);

	void EnemiesTurn();

 private:
	Robot*& player_;
	std::vector<Robot*>& robots_;
	MoveControl& move_control_;
};

#endif  // GAME_ENEMY_CONTROLLER_H_
