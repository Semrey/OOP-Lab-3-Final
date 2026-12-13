#include "EnemyController.h"

#include "RandomGenerator.h"
#include "Teleportation.h"

constexpr int kTeleportAttempts = 10;
constexpr int kTeleportRange = 2;
constexpr int kDirectionCount = 4;

EnemyController::EnemyController(Robot*& player, std::vector<Robot*>& robots,
                                 MoveControl& move_control)
    : player_(player), robots_(robots), move_control_(move_control) {}

void EnemyController::EnemiesTurn() {
	for (size_t i = 1; i < robots_.size(); ++i) {
		Robot* enemy = robots_[i];
		if (!player_->GetAlive()) break;
		if (!enemy->GetAlive()) continue;
		enemy->Log(LogCategory::kGameInfo, "Начало действий робота под управлением ИИ");
		enemy->UpdateStatusesStart();

		if (enemy->GetAbilityCount() > 0) {
			const AbilityTarget target = enemy->GetAbilityTarget(0);

			if (target == AbilityTarget::kSelf &&
			    enemy->GetHealth() < enemy->GetMaxHealth()) {
				enemy->UseAbility(0);
			} else if (target == AbilityTarget::kCell) {
				if (enemy->DistanceTo(player_->GetX(), player_->GetY()) <= kTeleportRange) {
					for (int attempt = 0; attempt < kTeleportAttempts; ++attempt) {
						const int target_x = enemy->GetX() + RandomGenerator::Int(-Teleportation::kRadius,
						                                                        Teleportation::kRadius);
						const int target_y = enemy->GetY() + RandomGenerator::Int(-Teleportation::kRadius,
						                                                        Teleportation::kRadius);
						if (enemy->UseAbility(0, {target_x, target_y}, move_control_)) {
							break;
						}
					}
				}
			}

			for (int step = 0; step < enemy->GetSpeed(); ++step) {
				if (!player_->GetAlive()) break;
				const int direction = RandomGenerator::Int(0, kDirectionCount - 1);
				int dx = 0;
				int dy = 0;

				switch (direction) {
					case 0:
						dy = 1;
						break;
					case 1:
						dy = -1;
						break;
					case 2:
						dx = 1;
						break;
					case 3:
						dx = -1;
						break;
					default:
						break;
				}

				move_control_.MoveRobot(*enemy, dx, dy);
			}
		}

		enemy->UpdateStatusesEnd();
	}
}
