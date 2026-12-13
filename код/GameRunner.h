#ifndef GAME_GAME_RUNNER_H_
#define GAME_GAME_RUNNER_H_

#include "InputHandler.h"
#include "IGame.h"
#include "Renderer.h"
#include "SaveManager.h"

class GameRunner {
 public:
	GameRunner(InputHandler& input, Renderer& renderer, SaveManager saves = SaveManager(),
	           ILogger* logger = nullptr);
	void RunMenu();
	// The caller owns game. Successful loading replaces it and deletes the old object.
	void Run(IGame*& game);

 private:
	bool ReadStartingAbility(AbilityKind& ability);
	bool ReadAction(IGame*& game);
	bool HandleRankChoice(IGame& game, CommandType& menu_command);
	bool ReadChoice(int count, int& choice, CommandType* menu_command = nullptr);
	void HandleFileCommand(CommandType command, IGame*& game);
	IGame* CreateGame();
	void ConfigureLogging();
	void UseAbility(IGame& game, int index);
	void UseItem(IGame& game);

	InputHandler& input_;
	Renderer& renderer_;
	SaveManager saves_;
	ILogger* logger_;
};

#endif  // GAME_GAME_RUNNER_H_
