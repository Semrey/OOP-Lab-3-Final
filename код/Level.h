#ifndef GAME_LEVEL_H_
#define GAME_LEVEL_H_

#include <cstddef>
#include <vector>

#include "AbilityController.h"
#include "CommandType.h"
#include "EnemyController.h"
#include "Field.h"
#include "MoveControl.h"
#include "Inventory.h"
#include "Robot.h"
#include "LevelState.h"

class FixedLevelGenerator;

class Level {
 public:
	explicit Level(const LevelState& state);
	LevelState GetState() const;
	static void ValidateCampaignSnapshot(const LevelState& level, bool player_actions);
	static void ValidateRobotCounts(const LevelState& level, int enemies, int allies);
	void SetLogger(ILogger* logger, std::uint64_t level_number) noexcept;
	Level(int field_width, int field_height, int num_enemies, int num_friends,
	     AbilityKind starting_ability = AbilityKind::kRoundHit);
	Level(Level& previous, int num_enemies, int num_friends, int enemy_rank,
	      int target_status_cells, bool keep_statuses = false);
	Level(const FixedLevelGenerator& generator, std::size_t map_index,
	      AbilityKind starting_ability, Level* previous = nullptr, bool keep_statuses = false);
	void BoostEnemyRanks(int bonus) noexcept;
	void AddRandomPlayerStatus();
	void DiscardRankReward();
	int GetInitialStatusCells() const;
	~Level();
	Level(const Level&) = delete;
	Level& operator=(const Level&) = delete;
	Level(Level&&) = delete;
	Level& operator=(Level&&) = delete;

	void PlayerTurn(CommandType command);
	void EnemiesTurn();
	void RestoreEnergy();
	void NextTurn();

	bool IsVictory() const;
	bool IsDefeat() const;
	bool IsOver() const;

	const Field& GetField() const;
	std::size_t GetRobotCount() const;
	const Robot* GetRobot(std::size_t index) const;
	const Robot* GetPlayer() const;
	int GetTurn() const;
	void ResetPlayerMoves();
	void ResetEnemyMoves();
	void UpdateVision();
	void DeleteDeadRobots();
	bool UsePlayerAbility(int index);
	bool UsePlayerAbility(int index, int dx, int dy);
	bool UsePlayerItem(int index);
	bool AddItemToPlayer(ItemType type, int count = 1);
	const Inventory& GetPlayerInventory() const;
	std::vector<AbilityKind> GetMissingAbilities() const;
	bool UnlockAbility(AbilityKind kind);
	bool UpgradeAbility(int index);
	void UpdatePlayerStatusesStart();
	void UpdatePlayerStatusesEnd();

 private:
	Level(int width, int height);
	Field field_;
	Robot* player_;
	std::vector<Robot*> robots_;
	MoveControl move_control_;
	EnemyController enemy_controller_;
	AbilityController ability_controller_;
	int turn_;
	int initial_status_cells_ = 0;

	void PrepareField(int enemies, int friends, int target_status_cells);
	void CreatePlayer(AbilityKind ability);
	void TakePlayer(Level& previous, bool keep_statuses) noexcept;
	void PlaceRobots(Level* previous, bool keep_statuses);
	void CreateOtherRobots(int num_enemies, int num_friends, int enemy_rank);
	void DeleteRobots();
};

#endif  // GAME_LEVEL_H_
