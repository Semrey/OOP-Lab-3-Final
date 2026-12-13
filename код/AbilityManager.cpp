#include "AbilityManager.h"

#include <algorithm>
#include <stdexcept>
#include "AbilityFactory.h"

#include "HealAbility.h"
#include "RangeHit.h"
#include "RoundHit.h"
#include "Teleportation.h"

#include "Robot.h"

AbilityManager::AbilityManager(const std::vector<AbilityState>& states)
    : AbilityManager() {
	if (states.size() > kMaxAbilities) {
		throw std::invalid_argument("Не больше четырёх способностей");
	}
	abilities_.reserve(states.size());
	for (const auto& state : states) {
		AddAbility(AbilityFactory{}.Restore(state));
	}
}

std::vector<AbilityState> AbilityManager::GetState() const {
	std::vector<AbilityState> states;
	states.reserve(abilities_.size());
	for (const auto* ability : abilities_) states.push_back(ability->GetState());
	return states;
}

AbilityManager::~AbilityManager() {
	for (IAbility* ability : abilities_) {
		delete ability;
	}
}

void AbilityManager::AddAbility(IAbility* ability) {
	if (!ability || std::find(abilities_.begin(), abilities_.end(), ability) != abilities_.end()) {
		return;
	}
	try {
		if (abilities_.size() == kMaxAbilities) {
			throw std::invalid_argument("Не больше четырёх способностей");
		}
		const AbilityKind kind = ability->GetState().kind;
		for (const IAbility* owned : abilities_) {
			if (owned->GetState().kind == kind) {
				throw std::invalid_argument("Повтор способности в слотах");
			}
		}
		abilities_.push_back(ability);
	} catch (...) {
		delete ability;
		throw;
	}
}

int AbilityManager::GetAbilityCount() const {
	return static_cast<int>(abilities_.size());
}

bool AbilityManager::HasAbility(const std::string& name) const {
	for (const IAbility* ability : abilities_) {
		if (ability->GetName() == name) {
			return true;
		}
	}
	return false;
}

void AbilityManager::UpgradeAbility(int index) {
	if (IAbility* ability = GetMutableAbility(index)) ability->Upgrade();
}

const IAbility* AbilityManager::GetAbility(int index) const {
	return index >= 0 && index < GetAbilityCount() ? abilities_[index] : nullptr;
}

IAbility* AbilityManager::GetMutableAbility(int index) {
	return index >= 0 && index < GetAbilityCount() ? abilities_[index] : nullptr;
}

AbilityTarget AbilityManager::GetTarget(int index) const {
	const IAbility* ability = GetAbility(index);
	return ability ? ability->GetTarget() : AbilityTarget::kNone;
}

template <typename Ability, typename... Args>
bool AbilityManager::Apply(Robot& user, int index, const char* target,
                           std::optional<std::pair<int, int>> target_position, Args&... args) {
	IAbility* slot = GetMutableAbility(index);
	if (!slot) {
		user.Log(LogCategory::kGameError, "Отсутствует способность в слоте ", index + 1LL);
		return false;
	}
	const int origin_x = user.GetX();
	const int origin_y = user.GetY();
	const auto record = [&](LogCategory category, const char* result) noexcept {
		if (target_position) {
			user.Log(category, slot->GetName(), " из (", origin_x, ',', origin_y, "), цель: ",
			         target, " (", target_position->first, ',', target_position->second, "): ", result);
		} else {
			user.Log(category, slot->GetName(), " из (", origin_x, ',', origin_y, "), цель: ",
			         target, ": ", result);
		}
	};
	Ability* ability = dynamic_cast<Ability*>(slot);
	if (!ability) {
		record(LogCategory::kGameError, "неверный тип цели");
		return false;
	}
	if (!user.CanUseAbility()) {
		record(LogCategory::kGameError, user.GetAlive() ? "применение запрещено статусом" : "робот погиб");
		return false;
	}
	const int cost = ability->GetEnergyCost();
	if (user.GetEnergy() < cost) {
		record(LogCategory::kGameError, "недостаточно энергии");
		return false;
	}
	if (!ability->Use(user, args...)) {
		record(LogCategory::kGameError, "недопустимая цель способности");
		return false;
	}
	user.SetEnergy(user.GetEnergy() - cost);
	record(LogCategory::kGameInfo, "способность применена");
	return true;
}

bool AbilityManager::UseAbility(Robot& user, int index) {
	return Apply<HealAbility>(user, index, "сам робот", std::nullopt);
}

bool AbilityManager::UseAbility(Robot& user, int index,
                                const std::vector<Robot*>& robots) {
	return Apply<RoundHit>(user, index, "область вокруг робота", std::nullopt, robots);
}

bool AbilityManager::UseAbility(Robot& user, int index, Robot& target) {
	return Apply<RangeHit>(user, index, target.GetRoleName(),
	                       std::pair{target.GetX(), target.GetY()}, target);
}

bool AbilityManager::UseAbility(Robot& user, int index, std::pair<int, int> target,
                                const MoveControl& move_control) {
	const auto logged_position = target;
	return Apply<Teleportation>(user, index, "клетка", logged_position, target, move_control);
}
