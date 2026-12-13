#ifndef GAME_SLOW_H_
#define GAME_SLOW_H_

#include "IStatus.h"

class Slow : public IStatus {
 public:
	static constexpr int kDefaultTurns = 1;
	Slow();
	explicit Slow(int steps);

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
	int steps_left_;
};

#endif  // GAME_SLOW_H_
