#ifndef GAME_ROBOT_H_
#define GAME_ROBOT_H_

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "AbilityManager.h"
#include "StatusManager.h"
#include "Inventory.h"
#include "LogMessage.h"
#include "RobotState.h"

class MoveControl;

class Robot {
 public:
	explicit Robot(bool is_friend = false, bool is_player = false);
	explicit Robot(const RobotState& state);
	RobotState GetState() const;
	void SetLogger(ILogger* logger, std::uint64_t level, int turn) noexcept;
	void SetLogTurn(int turn) noexcept;
	const char* GetRoleName() const noexcept;
	template <typename... Parts>
	void Log(LogCategory category, const Parts&... parts) const noexcept;
	~Robot();

	Robot(const Robot&) = delete;
	Robot& operator=(const Robot&) = delete;

	int GetMaxHealth() const;
	int GetMaxEnergy() const;
	int GetHealth() const;
	int GetAttack() const;
	int GetEnergy() const;
	int GetExperience() const;
	int GetExperienceToRank() const;
	int GetKillExperience() const;
	bool GetAlive() const;
	int GetRank() const;
	bool IsFriend() const;
	bool IsPlayer() const;
	int GetX() const;
	int GetY() const;
	long long DistanceTo(int x, int y) const;
	int GetSpeed() const;
	int GetStepsLeft() const;
	int GetVision() const;

	void SetMaxHealth(int new_max_health);
	void SetMaxEnergy(int new_max_energy);
	void SetHealth(int new_health);
	void SetAttack(int new_attack);
	void ApplyAttackBoost(int bonus, int duration);
	void SetEnergy(int new_energy);
	void SetKillExperience(int new_exp);

	void GainExperience(int value);
	static constexpr int kMaxStartingRank = 100;
	static constexpr int kInitialExperienceToRank = 100;
	static constexpr int kDefaultKillExperience = 50;
	void SetStartingRank(int rank) noexcept;
	void BeginNextLevel(bool keep_statuses) noexcept;
	void ReceiveDamage(int value);
	void Heal(int value);
	void Interaction(Robot& other);
	void SetPosition(int x, int y) noexcept;
	bool CanMove() const;
	void SpendSteps(int value);
	void ResetMoves();
	void SetVision(int value);
	bool HasPendingRankUp() const;
	bool SpendRankUp();

	void AddAbility(IAbility* ability);
	int GetAbilityCount() const;
	bool HasAbility(std::string name) const;
	void UpgradeAbility(int index);
	const IAbility* GetAbility(int index) const;
	AbilityTarget GetAbilityTarget(int index) const;
	bool CanUseAbility() const;
	bool UseAbility(int index);
	bool UseAbility(int index, const std::vector<Robot*>& robots);
	bool UseAbility(int index, Robot& target);
	bool UseAbility(int index, std::pair<int, int> target, const MoveControl& move_control);

	void AddStatus(IStatus* status);
	void UpdateStatusesStart();
	void UpdateStatusesEnd();

	Inventory& GetInventory();
	const Inventory& GetInventory() const;

 private:
	int max_health_;
	int max_energy_;
	int health_;
	int attack_;
	int energy_;
	int experience_;
	int experience_to_rank_;
	int kill_experience_;
	bool alive_;
	int rank_;
	bool is_friend_;
	bool is_player_;
	int x_;
	int y_;
	int speed_;
	int steps_left_;
	int vision_;
	int count_rank_up_;
	int temporary_attack_bonus_;
	int attack_boost_turns_left_;

	void UpdateAttackBoost();

	AbilityManager ability_manager_;
	StatusManager status_manager_;
	Inventory* inventory_;
	ILogger* logger_ = nullptr;
	std::uint64_t log_level_ = 0;
	int log_turn_ = 0;

	void IncreaseRank();
};

template <typename... Parts>
void Robot::Log(LogCategory category, const Parts&... parts) const noexcept {
	LogMessage::Write(logger_, category, "Уровень ", log_level_, ", ход ", log_turn_, ": ",
	                  GetRoleName(), " (", x_, ',', y_, "): ", parts...);
}

#endif  // GAME_ROBOT_H_
