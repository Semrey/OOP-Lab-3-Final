#include "Robot.h"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <optional>
#include <stdexcept>

#define MAX_HEALTH 100
#define MAX_ENERGY 100
#define ATTACK 50
#define EXPERIENCE 0
#define ALIVE true
#define RANK 1
#define X 0
#define Y 0
#define SPEED 3
#define VISION 3
#define HEALTH_RANK_UP 20
#define ENERGY_RANK_UP 20
#define ATTACK_RANK_UP 10
#define EXPERIENCE_TO_RANK_UP 30
#define HEAL 20
#define VISION_RANK_UP 1

#define MIN_MAX_HEALTH 1
#define MIN_MAX_ENERGY 1
#define MIN_EXPERIENCE_TO_RANK 1
#define MIN_KILL_EXPERIENCE 30
#define MIN_VISION 1

Robot::Robot(bool is_friend, bool is_player)
    : max_health_(MAX_HEALTH),
      max_energy_(MAX_ENERGY),
      health_(max_health_),
      attack_(ATTACK),
      energy_(max_energy_),
      experience_(EXPERIENCE),
      experience_to_rank_(kInitialExperienceToRank),
      kill_experience_(kDefaultKillExperience),
      alive_(ALIVE),
      rank_(RANK),
      is_friend_(is_friend || is_player),
      is_player_(is_player),
      x_(X),
      y_(Y),
      speed_(SPEED),
      steps_left_(SPEED),
      vision_(VISION),
      count_rank_up_(0),
      temporary_attack_bonus_(0),
      attack_boost_turns_left_(0),
      inventory_(is_player ? new Inventory() : nullptr) {}

Robot::Robot(const RobotState& state)
    : max_health_(state.max_health),
      max_energy_(state.max_energy),
      health_(state.health),
      attack_(state.attack),
      energy_(state.energy),
      experience_(state.experience),
      experience_to_rank_(state.experience_to_rank),
      kill_experience_(state.kill_experience),
      alive_(state.alive),
      rank_(state.rank),
      is_friend_(state.is_friend),
      is_player_(state.is_player),
      x_(state.x),
      y_(state.y),
      speed_(state.speed),
      steps_left_(state.steps_left),
      vision_(state.vision),
      count_rank_up_(state.pending_rank_ups),
      temporary_attack_bonus_(state.attack_bonus),
      attack_boost_turns_left_(state.attack_boost_turns),
      ability_manager_(state.abilities),
      status_manager_(state.statuses),
      inventory_(nullptr) {
	if (max_health_ < MIN_MAX_HEALTH || health_ < 0 || health_ > max_health_ ||
	    alive_ != (health_ > 0)) {
		throw std::invalid_argument("Несогласованное здоровье или состояние жизни робота");
	}
	if (max_energy_ < MIN_MAX_ENERGY || energy_ < 0 || energy_ > max_energy_ || attack_ < 0) {
		throw std::invalid_argument("Недопустимая энергия или атака робота");
	}
	if (experience_ < 0 || experience_to_rank_ < MIN_EXPERIENCE_TO_RANK ||
	    experience_ >= experience_to_rank_ || kill_experience_ < MIN_KILL_EXPERIENCE ||
	    rank_ < 1 || count_rank_up_ < 0 || count_rank_up_ >= rank_) {
		throw std::invalid_argument("Недопустимый опыт, ранг или число наград робота");
	}
	if (speed_ != SPEED || steps_left_ < 0 || steps_left_ > speed_ || vision_ < MIN_VISION) {
		throw std::invalid_argument("Недопустимые параметры движения или обзора робота");
	}
	if (temporary_attack_bonus_ < 0 || attack_boost_turns_left_ < 0 ||
	    (temporary_attack_bonus_ == 0) != (attack_boost_turns_left_ == 0)) {
		throw std::invalid_argument("Недопустимое временное усиление атаки робота");
	}
	if (is_player_ != state.inventory.has_value() || (is_player_ && !is_friend_)) {
		throw std::invalid_argument("Несогласованная роль или инвентарь робота");
	}
	if (state.inventory) inventory_ = new Inventory(*state.inventory);
}

RobotState Robot::GetState() const {
	return {max_health_, max_energy_, health_, attack_, energy_,
	        experience_, experience_to_rank_, kill_experience_,
	        alive_, is_friend_, is_player_, rank_, x_, y_, speed_, steps_left_, vision_,
	        count_rank_up_, temporary_attack_bonus_, attack_boost_turns_left_,
	        ability_manager_.GetState(), status_manager_.GetState(),
	        inventory_ ? std::optional{inventory_->GetState()} : std::nullopt};
}

Robot::~Robot() {
	delete inventory_;
}

void Robot::SetLogger(ILogger* logger, std::uint64_t level, int turn) noexcept {
	logger_ = logger;
	log_level_ = level;
	log_turn_ = turn;
}

void Robot::SetLogTurn(int turn) noexcept {
	log_turn_ = turn;
}

const char* Robot::GetRoleName() const noexcept {
	if (is_player_) return "Игрок";
	return is_friend_ ? "Союзник" : "Противник";
}

int Robot::GetMaxHealth() const { return max_health_; }
int Robot::GetMaxEnergy() const { return max_energy_; }
int Robot::GetHealth() const { return health_; }
int Robot::GetAttack() const {
	return attack_ + std::min(temporary_attack_bonus_, std::numeric_limits<int>::max() - attack_);
}
int Robot::GetEnergy() const { return energy_; }
int Robot::GetExperience() const { return experience_; }
int Robot::GetExperienceToRank() const { return experience_to_rank_; }
int Robot::GetKillExperience() const { return kill_experience_; }
bool Robot::GetAlive() const { return alive_; }
int Robot::GetRank() const { return rank_; }
bool Robot::IsFriend() const { return is_friend_; }
bool Robot::IsPlayer() const { return is_player_; }
int Robot::GetX() const { return x_; }
int Robot::GetY() const { return y_; }

long long Robot::DistanceTo(int x, int y) const {
	const auto dx = std::abs(static_cast<long long>(x) - x_);
	const auto dy = std::abs(static_cast<long long>(y) - y_);
	return std::max(dx, dy);
}

int Robot::GetSpeed() const { return speed_; }
int Robot::GetStepsLeft() const { return steps_left_; }
int Robot::GetVision() const { return vision_; }

void Robot::SetMaxHealth(int new_max_health) {
	max_health_ = std::max(MIN_MAX_HEALTH, new_max_health);
	if (health_ > max_health_) health_ = max_health_;
}

void Robot::SetMaxEnergy(int new_max_energy) {
	max_energy_ = std::max(MIN_MAX_ENERGY, new_max_energy);
	if (energy_ > max_energy_) energy_ = max_energy_;
}

void Robot::SetHealth(int new_health) {
	health_ = std::clamp(new_health, 0, max_health_);
	alive_ = (health_ > 0);
}

void Robot::SetAttack(int new_attack) {
	attack_ = std::max(0, new_attack);
}

void Robot::ApplyAttackBoost(int bonus, int duration) {
	if (bonus <= 0 || duration <= 0) return;

	temporary_attack_bonus_ += std::min(bonus, std::numeric_limits<int>::max() - temporary_attack_bonus_);
	attack_boost_turns_left_ = std::max(attack_boost_turns_left_, duration);
}

void Robot::UpdateAttackBoost() {
	if (attack_boost_turns_left_ <= 0) return;

	--attack_boost_turns_left_;
	if (attack_boost_turns_left_ == 0) {
		temporary_attack_bonus_ = 0;
	}
}

void Robot::SetEnergy(int new_energy) {
	energy_ = std::clamp(new_energy, 0, max_energy_);
}

void Robot::SetKillExperience(int new_exp) {
	kill_experience_ = std::max(MIN_KILL_EXPERIENCE, new_exp);
}

void Robot::IncreaseRank() {
	const auto increase = [](int& value, int amount) {
		value += std::min(amount, std::numeric_limits<int>::max() - value);
	};
	increase(rank_, 1);
	increase(max_health_, HEALTH_RANK_UP);
	health_ = max_health_;
	increase(max_energy_, ENERGY_RANK_UP);
	energy_ = max_energy_;
	increase(attack_, ATTACK_RANK_UP);
	increase(experience_to_rank_, EXPERIENCE_TO_RANK_UP);
	increase(vision_, VISION_RANK_UP);
}

void Robot::GainExperience(int value) {
	if (!GetAlive()) return;
	long long experience = static_cast<long long>(experience_) + std::max(0, value);
	while (experience >= experience_to_rank_) {
		experience -= experience_to_rank_;
		const int previous_rank = rank_;
		IncreaseRank();
		if (count_rank_up_ < rank_ - 1) ++count_rank_up_;
		if (rank_ != previous_rank) Log(LogCategory::kGameInfo, "Повышение ранга до ", rank_);
	}
	experience_ = static_cast<int>(experience);
}

void Robot::SetStartingRank(int rank) noexcept {
	if (!GetAlive()) return;
	const int target = std::min(rank, kMaxStartingRank);
	while (rank_ < target) IncreaseRank();
}

void Robot::BeginNextLevel(bool keep_statuses) noexcept {
	energy_ = max_energy_;
	if (!keep_statuses) status_manager_.Clear();
	temporary_attack_bonus_ = 0;
	attack_boost_turns_left_ = 0;
}

void Robot::ReceiveDamage(int value) {
	if (value > 0) {
		value = status_manager_.ChangeDamage(value);
		if (value > 0) SetHealth(health_ - value);
	}
}

void Robot::Heal(int value) {
	if (GetAlive() && value >= 0) {
		SetHealth(health_ + std::min(value, max_health_ - health_));
	}
}

void Robot::Interaction(Robot& other) {
	if (GetAlive() && other.GetAlive()) {
		const bool friendly = other.IsFriend() == IsFriend();
		const int previous_health = other.GetHealth();
		if (friendly) {
			other.Heal(HEAL);
		} else {
			other.ReceiveDamage(GetAttack());
			if (!other.GetAlive()) {
				GainExperience(other.GetKillExperience());
			}
		}
		Log(LogCategory::kGameInfo, friendly ? "Лечение робота " : "Атака робота ",
		    other.GetRoleName(), " (", other.GetX(), ',', other.GetY(), "), здоровье цели ",
		    previous_health, " -> ", other.GetHealth());
	}
}

void Robot::SetPosition(int x, int y) noexcept {
	x_ = x;
	y_ = y;
}

bool Robot::CanMove() const {
	if (!GetAlive() || steps_left_ <= 0) return false;
	return status_manager_.CanMove();
}

void Robot::SpendSteps(int value) {
	if (value < 0) return;
	steps_left_ = std::max(0, steps_left_ - value);
}

void Robot::ResetMoves() {
	steps_left_ = speed_;
}

void Robot::SetVision(int value) {
	vision_ = std::max(MIN_VISION, value);
}

bool Robot::HasPendingRankUp() const { return count_rank_up_ > 0; }

bool Robot::SpendRankUp() {
	if (count_rank_up_ > 0) {
		count_rank_up_--;
		return true;
	}
	return false;
}

void Robot::AddAbility(IAbility* ability) {
	ability_manager_.AddAbility(ability);
}

int Robot::GetAbilityCount() const {
	return ability_manager_.GetAbilityCount();
}

bool Robot::HasAbility(std::string name) const {
	return ability_manager_.HasAbility(name);
}

void Robot::UpgradeAbility(int index) {
	ability_manager_.UpgradeAbility(index);
}

const IAbility* Robot::GetAbility(int index) const {
	return ability_manager_.GetAbility(index);
}

AbilityTarget Robot::GetAbilityTarget(int index) const {
	return ability_manager_.GetTarget(index);
}

bool Robot::CanUseAbility() const {
	return GetAlive() && status_manager_.CanUseAbility();
}

bool Robot::UseAbility(int index) {
	return ability_manager_.UseAbility(*this, index);
}

bool Robot::UseAbility(int index, const std::vector<Robot*>& robots) {
	return ability_manager_.UseAbility(*this, index, robots);
}

bool Robot::UseAbility(int index, Robot& target) {
	return ability_manager_.UseAbility(*this, index, target);
}

bool Robot::UseAbility(int index, std::pair<int, int> target, const MoveControl& move_control) {
	return ability_manager_.UseAbility(*this, index, target, move_control);
}

void Robot::AddStatus(IStatus* status) {
	status_manager_.AddStatus(status, *this);
}

void Robot::UpdateStatusesStart() {
	status_manager_.UpdateStatusesStart(*this);
}

void Robot::UpdateStatusesEnd() {
	status_manager_.UpdateStatusesEnd(*this);
	UpdateAttackBoost();
}

Inventory& Robot::GetInventory() {
	if (!inventory_) {
		throw std::logic_error("У этого робота нет инвентаря");
	}
	return *inventory_;
}

const Inventory& Robot::GetInventory() const {
	if (!inventory_) {
		throw std::logic_error("У этого робота нет инвентаря");
	}
	return *inventory_;
}
