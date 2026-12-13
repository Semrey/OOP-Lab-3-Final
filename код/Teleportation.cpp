#include "Teleportation.h"

#include <stdexcept>

#include <algorithm>

#include "MoveControl.h"
#include "Robot.h"

#define TELEPORTATION_ENERGY_COST 40
#define TELEPORTATION_ENERGY_COST_DECREASE 2
#define TELEPORTATION_MIN_ENERGY_COST 1

Teleportation::Teleportation() : energy_cost_(TELEPORTATION_ENERGY_COST) {}

Teleportation::Teleportation(int parameter) : Teleportation() {
	if (parameter != TELEPORTATION_MIN_ENERGY_COST &&
	    (parameter < TELEPORTATION_ENERGY_COST_DECREASE || parameter > TELEPORTATION_ENERGY_COST ||
	     parameter % TELEPORTATION_ENERGY_COST_DECREASE != 0)) {
		throw std::invalid_argument("Недопустимый параметр способности Teleportation");
	}
	energy_cost_ = parameter;
}

AbilityState Teleportation::GetState() const {
	return {AbilityKind::kTeleportation, energy_cost_};
}

std::string_view Teleportation::GetName() const noexcept { return "Teleportation"; }

AbilityTarget Teleportation::GetTarget() const noexcept { return AbilityTarget::kCell; }

int Teleportation::GetEnergyCost() const { return energy_cost_; }

bool Teleportation::Use(Robot& user, std::pair<int, int> target, const MoveControl& move_control) {
	const auto [x, y] = target;
	if (user.DistanceTo(x, y) > kRadius || !move_control.CanTeleportTo(target)) return false;
	user.SetPosition(x, y);
	return true;
}

void Teleportation::Upgrade() { energy_cost_ = std::max(TELEPORTATION_MIN_ENERGY_COST, energy_cost_ - TELEPORTATION_ENERGY_COST_DECREASE); }
