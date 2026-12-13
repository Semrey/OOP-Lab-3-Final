#ifndef GAME_GAME_H_
#define GAME_GAME_H_

#include <limits>
#include <stdexcept>
#include <utility>
#include "IGame.h"

template <typename LevelGenerator>
class Game final : public IGame {
 public:
	explicit Game(AbilityKind ability, LevelGenerator generator = {},
	              DifficultySettings difficulty = {});
	// Takes ownership and clears level only after successful validation.
	Game(const GameState& state, LevelGenerator generator, Level*& level);
	~Game() override;
	Game(const Game&) = delete;
	Game& operator=(const Game&) = delete;

	const Level& GetLevel() const override;
	std::uint64_t GetLevelNumber() const override;
	GamePhase GetPhase() const override;
	const DifficultySettings& GetDifficulty() const override;
	GameState GetState() const override;
	bool CanSave() const override;
	void SetLogger(ILogger* logger) noexcept override;
	const LevelGenerator& GetGenerator() const;

	void Advance() override;

	void PlayerCommand(CommandType command) override;
	bool UseItem(int index) override;
	bool UseAbility(int index) override;
	bool UseAbility(int index, int dx, int dy) override;
	bool UnlockAbility(AbilityKind kind) override;
	bool UpgradeAbility(int index) override;

 private:
	bool CanAct() const;
	bool CanChooseRankReward() const;
	bool CanUseAbility() const;
	bool ResolveResult();

	LevelGenerator generator_;
	DifficultySettings difficulty_;
	Level* level_;
	std::uint64_t number_ = 1;
	GamePhase phase_ = GamePhase::kBeginTurn;
	bool ability_used_ = false;
	ILogger* logger_ = nullptr;
};

#include "Game.tpp"

#endif  // GAME_GAME_H_
