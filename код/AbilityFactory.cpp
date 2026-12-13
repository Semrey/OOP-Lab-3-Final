#include "AbilityFactory.h"

#include <stdexcept>
#include "HealAbility.h"
#include "RangeHit.h"
#include "RoundHit.h"
#include "Teleportation.h"

IAbility* AbilityFactory::Create(AbilityKind kind) const {
	switch (kind) {
		case AbilityKind::kRoundHit: return new RoundHit();
		case AbilityKind::kRangeHit: return new RangeHit();
		case AbilityKind::kHeal: return new HealAbility();
		case AbilityKind::kTeleportation: return new Teleportation();
	}
	throw std::invalid_argument("Неизвестный тип способности");
}

IAbility* AbilityFactory::Restore(const AbilityState& state) const {
	switch (state.kind) {
		case AbilityKind::kRoundHit: return new RoundHit(state.parameter);
		case AbilityKind::kRangeHit: return new RangeHit(state.parameter);
		case AbilityKind::kHeal: return new HealAbility(state.parameter);
		case AbilityKind::kTeleportation: return new Teleportation(state.parameter);
	}
	throw std::invalid_argument("Неизвестный тип способности");
}
