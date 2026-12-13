#ifndef GAME_BURN_H_
#define GAME_BURN_H_

#include "IStatus.h"

class Burn : public IStatus {
 public:
	static constexpr int kDefaultDamage = 5;
	static constexpr int kDefaultTurns = 3;
	Burn(int damage_per_turn, int steps);

	StatusState GetState() const override;
	std::string GetName() const override;
	void OnApply(Robot& target) override;
	void OnTurnStart(Robot& target) override;
	void OnTurnEnd(Robot& target) override;
	bool CanMove() const override;
	bool CanUseAbility() const override;
	int ChangeDamage(int damage) override;
	bool IsFinished() const override;
	void StackStatus(const IStatus& incoming) override;

 private:
	int damage_per_turn_;
	int steps_left_;
};

#endif  // GAME_BURN_H_
