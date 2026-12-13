#include "Level.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

#include "AbilityFactory.h"
#include "FixedLevelGenerator.h"
#include "RandomGenerator.h"
#include "Slow.h"
#include "StatusFactory.h"

constexpr int kMaxPlacementAttempts = 100;
// At most one map's worth of kills before the player's rank choices.
constexpr int kMaxPendingRewards =
    Field::kMaxSize * Field::kMaxSize * Robot::kDefaultKillExperience / Robot::kInitialExperienceToRank;
constexpr int kEnergyRestore = 5;

Level::Level(int field_width, int field_height)
    : field_(field_width, field_height),
      player_(nullptr),
      robots_(),
      move_control_(field_, robots_),
      enemy_controller_(player_, robots_, move_control_),
      ability_controller_(field_, player_, robots_, move_control_),
      turn_(0) {}

void Level::PrepareField(int num_enemies, int num_friends, int target_status_cells) {
	if (num_enemies < 0 || num_friends < 0) {
		throw std::invalid_argument("Количество противников и союзников должно быть неотрицательным");
	}
	const long long robot_count = 1LL + num_enemies + num_friends;
	initial_status_cells_ = field_.RandomGeneration(robot_count, target_status_cells);
	robots_.reserve(static_cast<std::size_t>(robot_count));
}

Level::Level(const LevelState& state) : Level(state.width, state.height) {
	const int area = state.width * state.height;
	if (state.turn < 0 || state.initial_status_cells < 0 ||
	    state.cells.size() != static_cast<std::size_t>(area) || state.robots.empty() ||
	    state.robots.size() > static_cast<std::size_t>(area)) {
		throw std::invalid_argument("Недопустимое состояние уровня");
	}
	int passable = 0;
	int status_cells = 0;
	for (int i = 0; i < area; ++i) {
		const auto& cell = state.cells[i];
		if (cell.passable) ++passable;
		if (!cell.statuses.empty()) ++status_cells;
		field_.GetCell(i % state.width, i / state.width) = Cell(cell);
	}
	if (state.initial_status_cells < status_cells || state.initial_status_cells > passable) {
		throw std::invalid_argument("Некорректное начальное число клеток со статусами");
	}
	std::vector<bool> occupied(area);
	robots_.reserve(state.robots.size());
	for (const auto& robot : state.robots) {
		if (robot.is_player != robots_.empty() || !field_.IsInside(robot.x, robot.y) ||
		    !field_.GetCell(robot.x, robot.y).GetState()) {
			throw std::invalid_argument("Некорректная позиция или роль робота");
		}
		const int index = robot.y * state.width + robot.x;
		if (robot.alive && occupied[index]) {
			throw std::invalid_argument("Позиции живых роботов пересекаются");
		}
		if (robot.alive) occupied[index] = true;
		robots_.push_back(new Robot(robot));
	}
	player_ = robots_.front();
	turn_ = state.turn;
	initial_status_cells_ = state.initial_status_cells;
}

void Level::ValidateCampaignSnapshot(const LevelState& level, bool player_actions) {
	constexpr int kPreviousSlowLimit = 2;
	const auto validate_durations = [](const std::vector<StatusState>& statuses, int maximum) {
		for (const auto& status : statuses) {
			if (status.kind == StatusKind::kSlow && status.remaining > maximum) {
				throw std::invalid_argument("Недопустимая длительность замедления");
			}
		}
	};
	for (const auto& cell : level.cells) validate_durations(cell.statuses, kPreviousSlowLimit);
	for (const auto& robot : level.robots) {
		// A restored rank choice can retain two stacks. The following turn can
		// add one before actions; ending that turn removes one again.
		const int maximum = kPreviousSlowLimit + (robot.is_player && player_actions ? Slow::kDefaultTurns : 0);
		validate_durations(robot.statuses, maximum);
		if (robot.pending_rank_ups > kMaxPendingRewards) {
			throw std::invalid_argument("Слишком много ожидающих наград за ранг");
		}
		if (robot.is_player) {
			if (robot.abilities.empty() || robot.abilities.size() > AbilityManager::kMaxAbilities) {
				throw std::invalid_argument("У игрока должно быть от одной до четырёх способностей");
			}
		} else if (robot.abilities.size() != 1 ||
		           (robot.abilities.front().kind != AbilityKind::kHeal &&
		            robot.abilities.front().kind != AbilityKind::kTeleportation)) {
			throw std::invalid_argument("Неигровому роботу требуется Heal или Teleportation");
		}
	}
}

void Level::ValidateRobotCounts(const LevelState& level, int enemies, int allies) {
	for (const auto& robot : level.robots) {
		if (robot.is_player) continue;
		if (robot.is_friend) --allies;
		else --enemies;
	}
	if (enemies < 0 || allies < 0) {
		throw std::invalid_argument("Количество роботов превышает исходный состав уровня");
	}
}

LevelState Level::GetState() const {
	LevelState state{field_.GetWidth(), field_.GetHeight(), turn_, initial_status_cells_, {}, {}};
	for (int y = 0; y < state.height; ++y) {
		for (int x = 0; x < state.width; ++x) {
			state.cells.push_back(field_.GetCell(x, y).GetSnapshot());
		}
	}
	for (const auto* robot : robots_) state.robots.push_back(robot->GetState());
	return state;
}

Level::Level(int width, int height, int num_enemies, int num_friends,
             AbilityKind starting_ability) : Level(width, height) {
	PrepareField(num_enemies, num_friends, -1);
	CreatePlayer(starting_ability);
	CreateOtherRobots(num_enemies, num_friends, 1);
	PlaceRobots(nullptr, false);
}

void Level::CreatePlayer(AbilityKind starting_ability) {
	player_ = new Robot(true, true);
	robots_.push_back(player_);
	player_->GetInventory().AddItem(ItemType::kMedkit, 1);
	player_->GetInventory().AddItem(ItemType::kEnergyCell, 1);
	player_->GetInventory().AddItem(ItemType::kAttackBoost, 1);
	ability_controller_.LearnAbility(starting_ability);
}

Level::Level(Level& previous, int num_enemies, int num_friends, int enemy_rank,
             int target_status_cells, bool keep_statuses)
    : Level(previous.field_.GetWidth(), previous.field_.GetHeight()) {
	PrepareField(num_enemies, num_friends, target_status_cells);
	robots_.push_back(nullptr);  // Reserved for the player until placement succeeds.
	CreateOtherRobots(num_enemies, num_friends, enemy_rank);
	PlaceRobots(&previous, keep_statuses);
}

Level::Level(const FixedLevelGenerator& generator, std::size_t map_index,
             AbilityKind starting_ability, Level* previous, bool keep_statuses)
    : Level(generator.GetDefinitions().at(map_index).width,
            generator.GetDefinitions().at(map_index).height) {
	const auto& map = generator.GetDefinitions()[map_index];
	if (previous && !previous->player_) {
		throw std::invalid_argument("На предыдущем уровне отсутствует игрок");
	}
	robots_.reserve(map.robots.size() + 1);
	const StatusFactory status_factory;
	for (int y = 0; y < map.height; ++y) {
		for (int x = 0; x < map.width; ++x) {
			const auto& definition = map.cells[y * map.width + x];
			auto& cell = field_.GetCell(x, y);
			cell.SetState(definition.terrain != '#');
			cell.SetDifficulty(definition.terrain == ',' ? Field::kRoughDifficulty : Field::kNormalDifficulty);
			if (!definition.statuses.empty()) ++initial_status_cells_;
			for (auto status : definition.statuses) cell.AddStatus(status_factory.Create(status));
		}
	}
	if (previous) robots_.push_back(nullptr);
	else CreatePlayer(starting_ability);
	const AbilityFactory ability_factory;
	for (const auto& definition : map.robots) {
		auto* robot = new Robot(definition.ally);
		robots_.push_back(robot);
		robot->SetStartingRank(definition.rank);
		robot->SetPosition(definition.x, definition.y);
		robot->AddAbility(ability_factory.Create(definition.ability));
	}
	if (previous) TakePlayer(*previous, keep_statuses);
	player_->SetPosition(map.player_x, map.player_y);
}

void Level::CreateOtherRobots(int num_enemies, int num_friends, int enemy_rank) {
	for (int i = 0; i < num_enemies; ++i) {
		Robot* enemy = new Robot(false);
		robots_.push_back(enemy);
		enemy->SetStartingRank(enemy_rank);
		const auto kind = RandomGenerator::Int(0, 1) == 0 ? AbilityKind::kHeal : AbilityKind::kTeleportation;
		enemy->AddAbility(AbilityFactory{}.Create(kind));
	}

	for (int i = 0; i < num_friends; ++i) {
		Robot* friend_robot = new Robot(true);
		robots_.push_back(friend_robot);
		friend_robot->AddAbility(AbilityFactory{}.Create(AbilityKind::kTeleportation));
	}

}

void Level::PlaceRobots(Level* previous, bool keep_statuses) {
	std::vector<std::pair<int, int>> positions;
	positions.reserve(robots_.size());
	for (size_t i = 0; i < robots_.size(); ++i) {
		for (int attempt = 0; attempt < kMaxPlacementAttempts; ++attempt) {
			const int x = RandomGenerator::Int(0, field_.GetWidth() - 1);
			const int y = RandomGenerator::Int(0, field_.GetHeight() - 1);
			if (!field_.GetCell(x, y).GetState()) continue;

			if (std::find(positions.begin(), positions.end(), std::pair{x, y}) == positions.end()) {
				positions.emplace_back(x, y);
				break;
			}
		}

		if (positions.size() == i) {
			throw std::runtime_error("Не удалось разместить робота");
		}
	}
	// All allocations and placement checks precede the ownership transfer.
	if (previous) TakePlayer(*previous, keep_statuses);
	for (size_t i = 0; i < robots_.size(); ++i) {
		robots_[i]->SetPosition(positions[i].first, positions[i].second);
	}
}

void Level::TakePlayer(Level& previous, bool keep_statuses) noexcept {
	player_ = previous.player_;
	previous.player_ = nullptr;
	previous.robots_.front() = nullptr;
	robots_.front() = player_;
	player_->BeginNextLevel(keep_statuses);
}

void Level::BoostEnemyRanks(int bonus) noexcept {
	if (bonus == 0) return;
	for (Robot* robot : robots_) {
		if (!robot->IsFriend()) robot->SetStartingRank(robot->GetRank() + bonus);
	}
}

void Level::AddRandomPlayerStatus() {
	player_->AddStatus(StatusFactory{}.CreateRandom());
}

void Level::SetLogger(ILogger* logger, std::uint64_t level_number) noexcept {
	for (auto* robot : robots_) robot->SetLogger(logger, level_number, turn_);
}

void Level::DiscardRankReward() { player_->SpendRankUp(); }

void Level::PlayerTurn(CommandType command) {
	switch (command) {
		case CommandType::kMoveUp:
			move_control_.MoveRobot(*player_, 0, -1);
			break;
		case CommandType::kMoveLeft:
			move_control_.MoveRobot(*player_, -1, 0);
			break;
		case CommandType::kMoveDown:
			move_control_.MoveRobot(*player_, 0, 1);
			break;
		case CommandType::kMoveRight:
			move_control_.MoveRobot(*player_, 1, 0);
			break;
		default:
			break;
	}
}

void Level::EnemiesTurn() { enemy_controller_.EnemiesTurn(); }

void Level::RestoreEnergy() {
	for (Robot* robot : robots_) {
		const int energy = robot->GetEnergy();
		robot->SetEnergy(energy + std::min(kEnergyRestore, robot->GetMaxEnergy() - energy));
	}
}

void Level::NextTurn() {
	if (turn_ < std::numeric_limits<int>::max()) {
		++turn_;
		for (auto* robot : robots_) robot->SetLogTurn(turn_);
	}
}

bool Level::IsVictory() const {
	if (IsDefeat()) return false;
	for (size_t i = 1; i < robots_.size(); ++i) {
		if (!robots_[i]->IsFriend()) return false;
	}
	return true;
}

bool Level::IsDefeat() const { return !player_->GetAlive(); }

bool Level::IsOver() const { return IsDefeat() || IsVictory(); }

const Field& Level::GetField() const { return field_; }

int Level::GetInitialStatusCells() const { return initial_status_cells_; }

std::size_t Level::GetRobotCount() const { return robots_.size(); }

const Robot* Level::GetRobot(std::size_t index) const {
	return index < robots_.size() ? robots_[index] : nullptr;
}

const Robot* Level::GetPlayer() const { return player_; }

int Level::GetTurn() const { return turn_; }

void Level::ResetPlayerMoves() { player_->ResetMoves(); }

void Level::ResetEnemyMoves() {
	for (size_t i = 1; i < robots_.size(); ++i) {
		robots_[i]->ResetMoves();
	}
}

void Level::UpdateVision() {
	for (int y = 0; y < field_.GetHeight(); ++y) {
		for (int x = 0; x < field_.GetWidth(); ++x) {
			if (player_->DistanceTo(x, y) > player_->GetVision()) continue;

			Cell& cell = field_.GetCell(x, y);
			if (!cell.GetState()) cell.SetDiscovered(true);
		}
	}
}

Level::~Level() { DeleteRobots(); }

void Level::DeleteRobots() {
	for (Robot* robot : robots_) {
		delete robot;
	}
}

void Level::DeleteDeadRobots() {
	for (size_t i = 1; i < robots_.size();) {
		if (!robots_[i]->GetAlive()) {
			delete robots_[i];
			robots_.erase(robots_.begin() + i);
		} else {
			++i;
		}
	}
}

bool Level::UsePlayerAbility(int index) {
	return ability_controller_.UsePlayerAbility(index);
}

bool Level::UsePlayerAbility(int index, int dx, int dy) {
	return ability_controller_.UsePlayerAbility(index, dx, dy);
}

std::vector<AbilityKind> Level::GetMissingAbilities() const {
	return ability_controller_.GetMissingAbilities();
}

bool Level::UnlockAbility(AbilityKind kind) {
	return ability_controller_.UnlockAbility(kind);
}

bool Level::UpgradeAbility(int index) {
	return ability_controller_.UpgradeAbility(index);
}

void Level::UpdatePlayerStatusesStart() { player_->UpdateStatusesStart(); }

void Level::UpdatePlayerStatusesEnd() { player_->UpdateStatusesEnd(); }


bool Level::UsePlayerItem(int index) {
	if (!player_->GetAlive() || player_->GetStepsLeft() <= 0) {
		player_->Log(LogCategory::kGameError, "Предмет недоступен: робот не может действовать");
		return false;
	}
	if (!player_->GetInventory().UseItem(index, *player_)) return false;
	constexpr int kItemStepCost = 1;
	player_->SpendSteps(kItemStepCost);
	return true;
}

bool Level::AddItemToPlayer(ItemType type, int count) {
	return player_->GetInventory().AddItem(type, count);
}

const Inventory& Level::GetPlayerInventory() const {
	return player_->GetInventory();
}
