#ifndef GAME_TELEPORTATION_H_
#define GAME_TELEPORTATION_H_

#include <utility>

#include "IAbility.h"

class Robot;
class MoveControl;

class Teleportation : public IAbility {
 public:
	static constexpr int kRadius = 5;
	Teleportation();
	explicit Teleportation(int parameter);
	AbilityState GetState() const override;
	std::string_view GetName() const noexcept override;
	AbilityTarget GetTarget() const noexcept override;
	int GetEnergyCost() const override;
	void Upgrade() override;

 private:
	friend class AbilityManager;
	bool Use(Robot& user, std::pair<int, int> target, const MoveControl& move_control);

	int energy_cost_;
};

#endif  // GAME_TELEPORTATION_H_
