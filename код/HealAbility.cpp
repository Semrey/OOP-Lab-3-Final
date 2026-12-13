#include "HealAbility.h"

#include <limits>
#include <stdexcept>

#include "Robot.h"
#include "Shield.h"

#define HEAL_ABILITY_HEAL_AMOUNT 20
#define HEAL_ABILITY_ENERGY_COST 20
#define HEAL_ABILITY_HEAL_INCREASE 10

HealAbility::HealAbility() : heal_amount_(HEAL_ABILITY_HEAL_AMOUNT), energy_cost_(HEAL_ABILITY_ENERGY_COST) {}

HealAbility::HealAbility(int parameter) : HealAbility() {
	if (parameter < HEAL_ABILITY_HEAL_AMOUNT ||
	    (parameter - HEAL_ABILITY_HEAL_AMOUNT) % HEAL_ABILITY_HEAL_INCREASE != 0) {
		throw std::invalid_argument("Недопустимый параметр способности HealAbility");
	}
	heal_amount_ = parameter;
}

AbilityState HealAbility::GetState() const {
	return {AbilityKind::kHeal, heal_amount_};
}

std::string_view HealAbility::GetName() const noexcept { return "HealAbility"; }

AbilityTarget HealAbility::GetTarget() const noexcept { return AbilityTarget::kSelf; }

int HealAbility::GetEnergyCost() const { return energy_cost_; }

bool HealAbility::Use(Robot& user) {
	int health_before = user.GetHealth();
	user.Heal(heal_amount_);
	int health_after = user.GetHealth();
	int actually_healed = health_after - health_before;

	int overflow = heal_amount_ - actually_healed;

	if (overflow > 0) {
		user.AddStatus(new Shield(overflow));
	}
	return true;
}

void HealAbility::Upgrade() {
	if (heal_amount_ <= std::numeric_limits<int>::max() - HEAL_ABILITY_HEAL_INCREASE) {
		heal_amount_ += HEAL_ABILITY_HEAL_INCREASE;
	}
}
