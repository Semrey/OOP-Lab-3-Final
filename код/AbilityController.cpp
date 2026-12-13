#include "AbilityController.h"
#include "AbilityFactory.h"

AbilityController::AbilityController(Field& field, Robot*& player,
                                     std::vector<Robot*>& robots, const MoveControl& move_control)
    : field_(field), player_(player), robots_(robots), move_control_(move_control) {}

bool AbilityController::UsePlayerAbility(int index) {
	switch (player_->GetAbilityTarget(index)) {
		case AbilityTarget::kSelf:
			return player_->UseAbility(index);
		case AbilityTarget::kNearbyRobots:
			return player_->UseAbility(index, robots_);
		case AbilityTarget::kNone:
			player_->Log(LogCategory::kGameError, "Отсутствует способность в слоте ", index + 1LL);
			return false;
		default:
			player_->Log(LogCategory::kGameError, "Для способности требуется цель");
			return false;
	}
}

bool AbilityController::UsePlayerAbility(int index, int dx, int dy) {
	const long long x = static_cast<long long>(player_->GetX()) + dx;
	const long long y = static_cast<long long>(player_->GetY()) + dy;
	if (x < 0 || x >= field_.GetWidth() || y < 0 || y >= field_.GetHeight()) {
		player_->Log(LogCategory::kGameError, "Цель способности за пределами поля: (", x, ',', y, ')');
		return false;
	}
	switch (player_->GetAbilityTarget(index)) {
		case AbilityTarget::kCell:
			return player_->UseAbility(index, {static_cast<int>(x), static_cast<int>(y)},
			                           move_control_);
		case AbilityTarget::kRobot:
			for (Robot* target : robots_) {
				if (target->GetAlive() && target->GetX() == x && target->GetY() == y) {
					return player_->UseAbility(index, *target);
				}
			}
			player_->Log(LogCategory::kGameError, "Нет живой цели способности в (", x, ',', y, ')');
			return false;
		case AbilityTarget::kNone:
			player_->Log(LogCategory::kGameError, "Отсутствует способность в слоте ", index + 1LL);
			return false;
		default:
			player_->Log(LogCategory::kGameError, "Способность не принимает выбранные координаты");
			return false;
	}
}

std::vector<AbilityKind> AbilityController::GetMissingAbilities() const {
	std::vector<AbilityKind> missing;
	if (!player_->HasAbility("RoundHit")) missing.push_back(AbilityKind::kRoundHit);
	if (!player_->HasAbility("RangeHit")) missing.push_back(AbilityKind::kRangeHit);
	if (!player_->HasAbility("HealAbility")) missing.push_back(AbilityKind::kHeal);
	if (!player_->HasAbility("Teleportation")) {
		missing.push_back(AbilityKind::kTeleportation);
	}
	return missing;
}

bool AbilityController::LearnAbility(AbilityKind kind) {
	for (AbilityKind available : GetMissingAbilities()) {
		if (available != kind) continue;
		player_->AddAbility(AbilityFactory{}.Create(kind));
		return true;
	}
	return false;
}

bool AbilityController::UnlockAbility(AbilityKind kind) {
	if (!player_->HasPendingRankUp() || !LearnAbility(kind)) {
		player_->Log(LogCategory::kGameError, "Нельзя изучить выбранную способность");
		return false;
	}
	const bool spent = player_->SpendRankUp();
	player_->Log(LogCategory::kGameInfo, "Изучена способность ",
	             player_->GetAbility(player_->GetAbilityCount() - 1)->GetName());
	return spent;
}

bool AbilityController::UpgradeAbility(int index) {
	if (!player_->HasPendingRankUp() || !player_->GetAbility(index)) {
		player_->Log(LogCategory::kGameError, "Нельзя улучшить способность в слоте ", index + 1LL);
		return false;
	}
	player_->UpgradeAbility(index);
	const bool spent = player_->SpendRankUp();
	player_->Log(LogCategory::kGameInfo, "Улучшена способность ", player_->GetAbility(index)->GetName());
	return spent;
}
