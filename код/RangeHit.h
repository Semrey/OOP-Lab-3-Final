#ifndef GAME_RANGEHIT_H_
#define GAME_RANGEHIT_H_

#include "IAbility.h"

class Robot;

class RangeHit : public IAbility {
 public:
	RangeHit();
	explicit RangeHit(int parameter);
	AbilityState GetState() const override;
	std::string_view GetName() const noexcept override;
	AbilityTarget GetTarget() const noexcept override;
	int GetEnergyCost() const override;
	void Upgrade() override;

 private:
	friend class AbilityManager;
	bool Use(Robot& user, Robot& target);

	int energy_cost_;
	int radius_;
	int damage_;
};

#endif  // GAME_RANGEHIT_H_
