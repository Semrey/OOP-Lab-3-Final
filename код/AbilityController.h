#ifndef GAME_ABILITY_CONTROLLER_H_
#define GAME_ABILITY_CONTROLLER_H_

#include <vector>

#include "Field.h"
#include "Robot.h"

class MoveControl;

class AbilityController {
 public:
	AbilityController(Field& field, Robot*& player,
	                  std::vector<Robot*>& robots, const MoveControl& move_control);

	bool UsePlayerAbility(int index);
	bool UsePlayerAbility(int index, int dx, int dy);
	std::vector<AbilityKind> GetMissingAbilities() const;
	bool LearnAbility(AbilityKind kind);
	bool UnlockAbility(AbilityKind kind);
	bool UpgradeAbility(int index);

 private:
	Field& field_;
	Robot*& player_;
	std::vector<Robot*>& robots_;
	const MoveControl& move_control_;
};

#endif  // GAME_ABILITY_CONTROLLER_H_
