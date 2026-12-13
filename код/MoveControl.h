#ifndef GAME_MOVECONTROL_H_
#define GAME_MOVECONTROL_H_

#include <utility>
#include <vector>

#include "Field.h"
#include "Robot.h"

class MoveControl {
 public:
	MoveControl(Field& field, std::vector<Robot*>& robots);
	bool MoveRobot(Robot& robot, int dx, int dy);
	bool CanTeleportTo(std::pair<int, int> target) const;

 private:
	Field& field_;
	std::vector<Robot*>& robots_;
};

#endif  // GAME_MOVECONTROL_H_
