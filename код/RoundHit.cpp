#include "RoundHit.h"

#include <limits>
#include <stdexcept>
#include "Overload.h"


#include "Robot.h"

#define ROUND_HIT_ENERGY_COST 20
#define ROUND_HIT_RADIUS 1
#define ROUND_HIT_RADIUS_INCREASE 1

RoundHit::RoundHit() : energy_cost_(ROUND_HIT_ENERGY_COST), radius_(ROUND_HIT_RADIUS) {}

RoundHit::RoundHit(int parameter) : RoundHit() {
	if (parameter < ROUND_HIT_RADIUS) {
		throw std::invalid_argument("Недопустимый параметр способности RoundHit");
	}
	radius_ = parameter;
}

AbilityState RoundHit::GetState() const {
	return {AbilityKind::kRoundHit, radius_};
}

std::string_view RoundHit::GetName() const noexcept { return "RoundHit"; }

AbilityTarget RoundHit::GetTarget() const noexcept { return AbilityTarget::kNearbyRobots; }

int RoundHit::GetEnergyCost() const { return energy_cost_; }

bool RoundHit::Use(Robot& user, const std::vector<Robot*>& robots) {
	for (size_t i = 0; i < robots.size(); i++) {
		Robot* other = robots[i];

		if (!other->GetAlive()) continue;

		if (other->IsFriend() == user.IsFriend()) continue;
		if (user.DistanceTo(other->GetX(), other->GetY()) <= radius_) {
			other->ReceiveDamage(user.GetAttack());

			other->AddStatus(new Overload());

			if (!other->GetAlive()) {
				user.GainExperience(other->GetKillExperience());
			}
		}
	}
	return true;
}

void RoundHit::Upgrade() {
	if (radius_ <= std::numeric_limits<int>::max() - ROUND_HIT_RADIUS_INCREASE) {
		radius_ += ROUND_HIT_RADIUS_INCREASE;
	}
}
