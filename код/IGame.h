#ifndef GAME_I_GAME_H_
#define GAME_I_GAME_H_

#include <cstdint>

#include "DifficultySettings.h"
#include "GameState.h"
#include "Level.h"

class IGame {
 public:
	virtual ~IGame() = default;
	virtual const Level& GetLevel() const = 0;
	virtual std::uint64_t GetLevelNumber() const = 0;
	virtual GamePhase GetPhase() const = 0;
	virtual const DifficultySettings& GetDifficulty() const = 0;
	virtual GameState GetState() const = 0;
	virtual bool CanSave() const = 0;
	virtual void SetLogger(ILogger* logger) noexcept = 0;
	virtual void Advance() = 0;
	virtual void PlayerCommand(CommandType command) = 0;
	virtual bool UseItem(int index) = 0;
	virtual bool UseAbility(int index) = 0;
	virtual bool UseAbility(int index, int dx, int dy) = 0;
	virtual bool UnlockAbility(AbilityKind kind) = 0;
	virtual bool UpgradeAbility(int index) = 0;
};

#endif  // GAME_I_GAME_H_
