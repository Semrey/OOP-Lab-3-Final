#include "RangeHit.h"

#include <limits>
#include <stdexcept>


#include "Burn.h"
#include "Robot.h"

#define RANGE_HIT_ENERGY_COST 20
#define RANGE_HIT_RADIUS 3
#define RANGE_HIT_DAMAGE 20
#define RANGE_HIT_DAMAGE_INCREASE 10

RangeHit::RangeHit()
    : energy_cost_(RANGE_HIT_ENERGY_COST),
      radius_(RANGE_HIT_RADIUS),
      damage_(RANGE_HIT_DAMAGE) {}

RangeHit::RangeHit(int parameter) : RangeHit() {
	if (parameter < RANGE_HIT_DAMAGE || (parameter - RANGE_HIT_DAMAGE) % RANGE_HIT_DAMAGE_INCREASE != 0) {
		throw std::invalid_argument("Недопустимый параметр способности RangeHit");
	}
	damage_ = parameter;
}

AbilityState RangeHit::GetState() const {
	return {AbilityKind::kRangeHit, damage_};
}

std::string_view RangeHit::GetName() const noexcept { return "RangeHit"; }

AbilityTarget RangeHit::GetTarget() const noexcept { return AbilityTarget::kRobot; }

int RangeHit::GetEnergyCost() const { return energy_cost_; }

bool RangeHit::Use(Robot& user, Robot& target) {
	if (!target.GetAlive() || target.IsFriend() == user.IsFriend()) return false;
	if (user.DistanceTo(target.GetX(), target.GetY()) > radius_) return false;

	target.ReceiveDamage(damage_);
	target.AddStatus(new Burn(Burn::kDefaultDamage, Burn::kDefaultTurns));
	if (!target.GetAlive()) {
		user.GainExperience(target.GetKillExperience());
	}
	return true;
}

void RangeHit::Upgrade() {
	if (damage_ <= std::numeric_limits<int>::max() - RANGE_HIT_DAMAGE_INCREASE) {
		damage_ += RANGE_HIT_DAMAGE_INCREASE;
	}
}
