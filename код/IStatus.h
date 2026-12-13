#ifndef GAME_ISTATUS_H_
#define GAME_ISTATUS_H_

#include <string>
#include "StatusState.h"

class Robot;

class IStatus {
 public:
	virtual ~IStatus() = 0;

	virtual std::string GetName() const = 0;
	virtual void OnApply(Robot& target) = 0;
	virtual void OnTurnStart(Robot& target) = 0;
	virtual void OnTurnEnd(Robot& target) = 0;
	virtual bool CanMove() const = 0;
	virtual bool CanUseAbility() const = 0;
	virtual int ChangeDamage(int damage) = 0;
	virtual bool IsFinished() const = 0;
	virtual StatusState GetState() const = 0;
	virtual void StackStatus(const IStatus&) = 0;
};

inline IStatus::~IStatus() = default;

#endif  // GAME_ISTATUS_H_
