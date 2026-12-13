#ifndef GAME_OVERLOAD_H_
#define GAME_OVERLOAD_H_

#include "IStatus.h"

class Overload : public IStatus {
 public:
	Overload();
	explicit Overload(bool active);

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
	bool is_active_;
};

#endif  // GAME_OVERLOAD_H_
