#include "StatusFactory.h"

#include <iterator>
#include <stdexcept>
#include "Burn.h"
#include "ItemPickup.h"
#include "Overload.h"
#include "RandomGenerator.h"
#include "Shield.h"
#include "Slow.h"

IStatus* StatusFactory::Create(StatusKind kind) const {
	return Restore(GetInitialState(kind));
}

StatusState StatusFactory::GetInitialState(StatusKind kind) const {
	constexpr int kInitialShieldProtection = 20;
	switch (kind) {
		case StatusKind::kBurn: return {kind, Burn::kDefaultTurns, Burn::kDefaultDamage};
		case StatusKind::kSlow: return {kind, Slow::kDefaultTurns};
		case StatusKind::kOverload: return {kind, 0, 0, true};
		case StatusKind::kShield: return {kind, kInitialShieldProtection};
		case StatusKind::kMedkit:
		case StatusKind::kEnergyCell:
		case StatusKind::kAttackBoost: return {kind, 1};
	}
	throw std::invalid_argument("Неизвестный тип статуса");
}

IStatus* StatusFactory::CreateRandom() const {
	constexpr StatusKind kinds[] = {
	    StatusKind::kBurn, StatusKind::kSlow, StatusKind::kOverload, StatusKind::kShield};
	return Create(kinds[RandomGenerator::Int(0, static_cast<int>(std::size(kinds)) - 1)]);
}

IStatus* StatusFactory::Restore(const StatusState& state) const {
	if (state.remaining < 0 || state.damage < 0 ||
	    (state.kind != StatusKind::kBurn && state.damage != 0)) {
		throw std::invalid_argument("Недопустимые параметры статуса");
	}
	switch (state.kind) {
		case StatusKind::kBurn:
			if (!state.flag) return new Burn(state.damage, state.remaining);
			break;
		case StatusKind::kSlow:
			if (!state.flag) return new Slow(state.remaining);
			break;
		case StatusKind::kOverload:
			if (state.remaining == 0) return new Overload(state.flag);
			break;
		case StatusKind::kShield:
			if (!state.flag) return new Shield(state.remaining);
			break;
		case StatusKind::kMedkit:
		case StatusKind::kEnergyCell:
		case StatusKind::kAttackBoost: {
			if (state.remaining == 0 && !state.flag) break;
			const auto type = state.kind == StatusKind::kMedkit ? ItemType::kMedkit :
			    state.kind == StatusKind::kEnergyCell ? ItemType::kEnergyCell : ItemType::kAttackBoost;
			return new ItemPickup(type, state.remaining, state.flag);
		}
	}
	throw std::invalid_argument("Недопустимое состояние статуса");
}
