#ifndef GAME_HEALABILITY_H_
#define GAME_HEALABILITY_H_

#include "IAbility.h"

class Robot;

class HealAbility : public IAbility {
 public:
	HealAbility();
	explicit HealAbility(int parameter);
	AbilityState GetState() const override;

	std::string_view GetName() const noexcept override;
	AbilityTarget GetTarget() const noexcept override;
	int GetEnergyCost() const override;
	void Upgrade() override;

 private:
	friend class AbilityManager;
	bool Use(Robot& user);

	int heal_amount_;
	int energy_cost_;
};

#endif  // GAME_HEALABILITY_H_
