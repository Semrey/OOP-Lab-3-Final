#include "Burn.h"

#include <algorithm>
#include <limits>
#include "Robot.h"

Burn::Burn(int damage_per_turn, int steps)
    : damage_per_turn_(damage_per_turn), steps_left_(steps) {}

StatusState Burn::GetState() const {
	return {StatusKind::kBurn, steps_left_, damage_per_turn_};
}

std::string Burn::GetName() const { return "Burn"; }

void Burn::OnApply(Robot&) {}

void Burn::OnTurnStart(Robot&) {}

void Burn::OnTurnEnd(Robot& robot) {
	if (IsFinished()) return;
	robot.ReceiveDamage(damage_per_turn_);
	--steps_left_;
}

bool Burn::CanMove() const { return true; }

bool Burn::CanUseAbility() const { return true; }

int Burn::ChangeDamage(int damage) { return damage; }

bool Burn::IsFinished() const { return steps_left_ <= 0; }

void Burn::StackStatus(const IStatus& incoming) {
	if (const auto* burn = dynamic_cast<const Burn*>(&incoming)) {
		steps_left_ += std::min(burn->steps_left_, std::numeric_limits<int>::max() - steps_left_);
	}
}
