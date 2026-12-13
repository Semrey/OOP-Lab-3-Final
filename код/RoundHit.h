#ifndef GAME_ROUNDHIT_H_
#define GAME_ROUNDHIT_H_

#include <vector>

#include "IAbility.h"

class Robot;

class RoundHit : public IAbility {
 public:
	RoundHit();
	explicit RoundHit(int parameter);
	AbilityState GetState() const override;
	std::string_view GetName() const noexcept override;
	AbilityTarget GetTarget() const noexcept override;
	int GetEnergyCost() const override;
	void Upgrade() override;

 private:
	friend class AbilityManager;
	bool Use(Robot& user, const std::vector<Robot*>& robots);

	int energy_cost_;
	int radius_;
};

#endif  // GAME_ROUNDHIT_H_
