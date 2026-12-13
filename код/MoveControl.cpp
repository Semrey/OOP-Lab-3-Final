#include "MoveControl.h"

MoveControl::MoveControl(Field& field, std::vector<Robot*>& robots)
    : field_(field), robots_(robots) {}

bool MoveControl::CanTeleportTo(std::pair<int, int> target) const {
	const auto [x, y] = target;
	const Field& field = field_;
	if (!field.IsInside(x, y) || !field.GetCell(x, y).GetState()) return false;
	for (const Robot* robot : robots_) {
		if (robot->GetAlive() && robot->GetX() == x && robot->GetY() == y) return false;
	}
	return true;
}

bool MoveControl::MoveRobot(Robot& robot, int dx, int dy) {
	const int old_x = robot.GetX();
	const int old_y = robot.GetY();
	const long long target_x = static_cast<long long>(old_x) + dx;
	const long long target_y = static_cast<long long>(old_y) + dy;

	if (!robot.CanMove()) {
		robot.Log(LogCategory::kGameError, "Робот не может двигаться");
		return false;
	}

	if (target_x < 0 || target_x >= field_.GetWidth() ||
	    target_y < 0 || target_y >= field_.GetHeight()) {
		robot.Log(LogCategory::kGameError, "Движение за пределы поля: (", target_x, ',', target_y, ')');
		return false;
	}

	const int new_x = static_cast<int>(target_x);
	const int new_y = static_cast<int>(target_y);
	if (!field_.GetCell(new_x, new_y).GetState()) {
		robot.Log(LogCategory::kGameError, "Движение на препятствие: (", new_x, ',', new_y, ')');
		return false;
	}

	for (size_t i = 0; i < robots_.size(); ++i) {
		Robot* other = robots_[i];
		if (other == &robot) continue;
		if (!other->GetAlive()) continue;
		if (other->GetX() != new_x || other->GetY() != new_y) continue;

		robot.Interaction(*other);
		robot.SpendSteps(field_.GetCell(new_x, new_y).GetDifficulty());
		return false;
	}

	robot.SetPosition(new_x, new_y);

	IStatus* cell_status = field_.GetCell(new_x, new_y).RandomStatus();
	if (cell_status != nullptr) {
		robot.AddStatus(cell_status);  // Робот забирает статус себе
	}

	robot.SpendSteps(field_.GetCell(new_x, new_y).GetDifficulty());
	robot.Log(LogCategory::kGameInfo, "Перемещение (", old_x, ',', old_y, ") -> (",
	          new_x, ',', new_y, ')');
	return true;
}
