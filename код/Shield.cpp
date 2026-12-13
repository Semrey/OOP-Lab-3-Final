#include "Shield.h"

#include <algorithm>
#include <limits>

Shield::Shield(int damage_blocked) : damage_blocked_(damage_blocked) {}

StatusState Shield::GetState() const {
	return {StatusKind::kShield, damage_blocked_};
}

std::string Shield::GetName() const { return "Shield"; }

void Shield::OnApply(Robot&) {}

void Shield::OnTurnStart(Robot&) {}

void Shield::OnTurnEnd(Robot&) {}

bool Shield::CanMove() const { return true; }

bool Shield::CanUseAbility() const { return true; }

int Shield::ChangeDamage(int damage) {
	if (damage <= damage_blocked_) {
		damage_blocked_ -= damage;
		return 0;
	}

	int remaining_damage = damage - damage_blocked_;
	damage_blocked_ = 0;
	return remaining_damage;
}

bool Shield::IsFinished() const { return damage_blocked_ <= 0; }

void Shield::StackStatus(const IStatus& incoming) {
	if (const auto* shield = dynamic_cast<const Shield*>(&incoming)) {
		damage_blocked_ += std::min(shield->GetDamageBlocked(),
		                            std::numeric_limits<int>::max() - damage_blocked_);
	}
}

int Shield::GetDamageBlocked() const { return damage_blocked_; }
