#include "GameRunner.h"

#include <exception>
#include <utility>
#include "FixedLevelGenerator.h"
#include "Game.h"
#include "LogMessage.h"
#include "RandomLevelGenerator.h"

GameRunner::GameRunner(InputHandler& input, Renderer& renderer, SaveManager saves, ILogger* logger)
    : input_(input), renderer_(renderer), saves_(std::move(saves)), logger_(logger) {}

bool GameRunner::ReadStartingAbility(AbilityKind& ability) {
	renderer_.ShowStartingAbilities();
	int choice;
	if (!ReadChoice(AbilityManager::kMaxAbilities, choice)) return false;
	switch (choice) {
		case 2: ability = AbilityKind::kRangeHit; break;
		case 3: ability = AbilityKind::kHeal; break;
		case 4: ability = AbilityKind::kTeleportation; break;
		default: ability = AbilityKind::kRoundHit; break;
	}
	return true;
}

bool GameRunner::ReadChoice(int count, int& choice, CommandType* menu_command) {
	bool valid;
	while (input_.ReadChoiceToken(count, choice, valid, menu_command)) {
		if (valid) return true;
		renderer_.ShowInvalidChoice();
	}
	return false;
}

bool GameRunner::HandleRankChoice(IGame& game, CommandType& menu_command) {
	const Robot& player = *game.GetLevel().GetPlayer();

	const auto missing = game.GetLevel().GetMissingAbilities();
	int action = game.GetDifficulty().Has(Modifier::kNoUpgrades) ? 1 : 2;
	if (action == 2 && !missing.empty()) {
		renderer_.ShowRankPrompt();
		if (!ReadChoice(2, action, &menu_command)) return false;
		if (menu_command != CommandType::kUnknown) return true;
	}
	int choice;
	const bool learn = action == 1;
	if (learn) {
		renderer_.ShowNewAbilities(missing);
		if (!ReadChoice(static_cast<int>(missing.size()), choice, &menu_command)) return false;
		if (menu_command != CommandType::kUnknown) return true;
		if (!game.UnlockAbility(missing[choice - 1])) {
			renderer_.ShowInvalidChoice();
			return true;
		}
	} else {
		renderer_.ShowUpgradeOptions(player);
		if (!ReadChoice(player.GetAbilityCount(), choice, &menu_command)) return false;
		if (menu_command != CommandType::kUnknown) return true;
		if (!game.UpgradeAbility(choice - 1)) {
			renderer_.ShowInvalidChoice();
			return true;
		}
	}
	renderer_.ShowRankResult(learn);
	return true;
}

void GameRunner::UseItem(IGame& game) {
	renderer_.ShowItemPrompt();
	int choice;
	bool valid;
	if (!input_.ReadChoiceToken(Inventory::kItemCount, choice, valid, nullptr, 0)) return;
	if (!valid) renderer_.ShowInvalidChoice();
	else if (choice != 0) renderer_.ShowItemResult(game.UseItem(choice - 1));
}

void GameRunner::UseAbility(IGame& game, int index) {
	const AbilityTarget target = game.GetLevel().GetPlayer()->GetAbilityTarget(index);
	if (target == AbilityTarget::kNone) {
		game.UseAbility(index);
		renderer_.ShowMissingSlot();
		return;
	}
	bool used;
	if (target == AbilityTarget::kCell || target == AbilityTarget::kRobot) {
		renderer_.ShowOffsetPrompt();
		int dx, dy;
		if (!input_.ReadOffset(dx, dy)) {
			renderer_.ShowInvalidOffset();
			return;
		}
		if (dx == 0 && dy == 0) return;
		used = game.UseAbility(index, dx, dy);
	} else {
		used = game.UseAbility(index);
	}
	renderer_.ShowAbilityResult(used);
}

bool GameRunner::ReadAction(IGame*& game) {
	renderer_.ShowTurnPrompt(input_.GetBindings());
	CommandType command;
	if (!input_.ReadCommand(command) || command == CommandType::kExit) return false;
	if (command == CommandType::kSave || command == CommandType::kLoad) {
		HandleFileCommand(command, game);
	} else if (command == CommandType::kChangeView) {
		renderer_.ChangeMode();
	} else if (command == CommandType::kInventory) {
		UseItem(*game);
	} else if (command >= CommandType::kAbility1 && command <= CommandType::kAbility4) {
		UseAbility(*game, static_cast<int>(command) - static_cast<int>(CommandType::kAbility1));
	} else {
		game->PlayerCommand(command);
	}
	return true;
}

void GameRunner::HandleFileCommand(CommandType command, IGame*& game) {
	const bool save = command == CommandType::kSave;
	LogMessage::Write(logger_, LogCategory::kProgramInfo,
	                  save ? "Попытка сохранения" : "Попытка загрузки");
	try {
		bool legacy_save = false;
		if (save) {
			saves_.Save(*game);
		} else {
			auto* restored = saves_.Load(&legacy_save);
			restored->SetLogger(logger_);
			IGame* previous = game;
			game = restored;
			delete previous;
		}
		LogMessage::Write(logger_, LogCategory::kProgramInfo,
		                  save ? "Игра сохранена" : "Игра загружена");
		renderer_.ShowFileResult(save, nullptr);
		if (legacy_save) renderer_.ShowLegacySaveNotice();
	} catch (const std::exception& error) {
		LogMessage::Write(logger_, LogCategory::kProgramError,
		                  save ? "Ошибка сохранения: " : "Ошибка загрузки: ", error.what());
		renderer_.ShowFileResult(save, error.what());
	}
}

void GameRunner::Run(IGame*& game) {
	if (logger_) game->SetLogger(logger_);
	for (;;) {
		game->Advance();
		const GamePhase phase = game->GetPhase();
		if (phase == GamePhase::kRankChoice) {
			renderer_.ShowRankCommands(input_.GetBindings());
			CommandType menu_command = CommandType::kUnknown;
			if (!HandleRankChoice(*game, menu_command)) return;
			if (menu_command == CommandType::kExit) return;
			if (menu_command != CommandType::kUnknown) HandleFileCommand(menu_command, game);
			continue;
		}
		renderer_.Render(game->GetLevel(), game->GetLevelNumber());
		if (phase == GamePhase::kVictory || phase == GamePhase::kDefeat) {
			renderer_.ShowGameResult(phase == GamePhase::kVictory);
			return;
		}
		if (!ReadAction(game)) return;
	}
}

void GameRunner::RunMenu() {
	for (;;) {
		renderer_.ShowMainMenu(logger_ != nullptr);
		int choice;
		if (!ReadChoice(logger_ ? 4 : 3, choice) || choice == 3) return;
		if (choice == 4) {
			ConfigureLogging();
			continue;
		}
		IGame* game = nullptr;
		try {
			if (choice == 2) HandleFileCommand(CommandType::kLoad, game);
			else game = CreateGame();
			if (game) {
				renderer_.ShowDifficulty(game->GetDifficulty());
				Run(game);
				LogMessage::Write(logger_, LogCategory::kProgramInfo, "Возврат в главное меню");
			}
		} catch (const std::exception& error) {
			delete game;
			LogMessage::Write(logger_, LogCategory::kProgramError, "Ошибка игры: ", error.what());
			renderer_.ShowError(error.what());
			continue;
		}
		delete game;
	}
}

void GameRunner::ConfigureLogging() {
	for (;;) {
		renderer_.ShowLoggingSettings(*logger_);
		int choice;
		constexpr int kBack = kLogCategoryCount + 1;
		if (!ReadChoice(kBack, choice) || choice == kBack) return;
		const auto category = static_cast<LogCategory>(choice - 1);
		logger_->SetEnabled(category, !logger_->IsEnabled(category));
	}
}

IGame* GameRunner::CreateGame() {
	renderer_.ShowCampaignModes();
	int mode;
	if (!ReadChoice(3, mode)) return nullptr;
	renderer_.ShowDifficultyMenu();
	int difficulty_choice;
	if (!ReadChoice(DifficultySettings::kDifficultyCount, difficulty_choice)) return nullptr;
	AbilityKind ability;
	if (!ReadStartingAbility(ability)) return nullptr;

	const DifficultySettings difficulty(difficulty_choice - 1);
	IGame* game;
	if (mode == 1) game = new Game<RandomLevelGenerator<kRandomCampaignLevels>>(ability, {}, difficulty);
	else if (mode == 2) game = new Game<EndlessLevelGenerator>(ability, {}, difficulty);
	else game = new Game<FixedLevelGenerator>(ability, FixedLevelGenerator("levels.txt"), difficulty);
	constexpr const char* modes[] = {"случайная", "бесконечная", "фиксированная"};
	constexpr const char* difficulties[] = {"лёгкая", "обычная", "сложная", "экстремальная"};
	LogMessage::Write(logger_, LogCategory::kProgramInfo, "Новая игра, кампания: ",
	                  modes[mode - 1], ", сложность: ", difficulties[difficulty_choice - 1]);
	return game;
}
