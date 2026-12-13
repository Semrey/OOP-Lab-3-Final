#ifndef GAME_SHIELD_H_
#define GAME_SHIELD_H_

#include "IStatus.h"

class Shield : public IStatus {
 public:
	explicit Shield(int damage_blocked);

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

	int GetDamageBlocked() const;

 private:
	int damage_blocked_;
};

#endif  // GAME_SHIELD_H_
