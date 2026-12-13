#include "Slow.h"

#include <limits>
#include "Robot.h"

Slow::Slow() : steps_left_(kDefaultTurns) {}

Slow::Slow(int steps) : steps_left_(steps) {}

StatusState Slow::GetState() const {
	return {StatusKind::kSlow, steps_left_};
}

std::string Slow::GetName() const { return "Slow"; }

void Slow::OnApply(Robot&) {}

void Slow::OnTurnStart(Robot&) {}

void Slow::OnTurnEnd(Robot&) { steps_left_--; }

bool Slow::CanMove() const { return false; }

bool Slow::CanUseAbility() const { return true; }

int Slow::ChangeDamage(int damage) { return damage; }

bool Slow::IsFinished() const { return steps_left_ <= 0; }

void Slow::StackStatus(const IStatus&) {
	if (steps_left_ < std::numeric_limits<int>::max()) ++steps_left_;
}
