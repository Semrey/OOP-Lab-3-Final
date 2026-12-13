template <typename LevelGenerator>
Game<LevelGenerator>::Game(AbilityKind ability, LevelGenerator generator,
                           DifficultySettings difficulty)
    : generator_(std::move(generator)), difficulty_(difficulty),
      level_(generator_.CreateFirst(ability)) {
	level_->BoostEnemyRanks(difficulty_.GetEnemyRankBonus());
}

template <typename LevelGenerator>
Game<LevelGenerator>::Game(const GameState& state, LevelGenerator generator, Level*& level)
    : generator_(std::move(generator)), difficulty_(state.difficulty), level_(nullptr),
      number_(state.level_number), phase_(state.phase), ability_used_(state.ability_used) {
	if (!level || state.mode != LevelGenerator::kMode ||
	    state.level_limit != generator_.GetLevelLimit() || number_ == 0 ||
	    (state.level_limit != 0 && number_ > state.level_limit) ||
	    phase_ < GamePhase::kBeginTurn || phase_ > GamePhase::kDefeat ||
	    (phase_ == GamePhase::kNextLevel && (!generator_.HasNext(number_) || !level->IsVictory())) ||
	    (phase_ == GamePhase::kVictory && (generator_.HasNext(number_) || !level->IsVictory())) ||
	    (phase_ == GamePhase::kDefeat && !level->IsDefeat())) {
		throw std::invalid_argument("Несогласованное состояние кампании");
	}
	level_ = level;
	level = nullptr;
}

template <typename LevelGenerator>
GameState Game<LevelGenerator>::GetState() const {
	return {LevelGenerator::kMode, number_, generator_.GetLevelLimit(), phase_,
	        ability_used_, difficulty_.GetState()};
}

template <typename LevelGenerator>
bool Game<LevelGenerator>::CanSave() const {
	if (CanAct()) return !level_->IsVictory();
	return phase_ == GamePhase::kRankChoice && level_->GetPlayer()->GetAlive() &&
	       CanChooseRankReward();
}

template <typename LevelGenerator>
const LevelGenerator& Game<LevelGenerator>::GetGenerator() const { return generator_; }

template <typename LevelGenerator>
void Game<LevelGenerator>::SetLogger(ILogger* logger) noexcept {
	logger_ = logger;
	level_->SetLogger(logger_, number_);
}

template <typename LevelGenerator>
Game<LevelGenerator>::~Game() { delete level_; }

template <typename LevelGenerator>
const Level& Game<LevelGenerator>::GetLevel() const { return *level_; }

template <typename LevelGenerator>
std::uint64_t Game<LevelGenerator>::GetLevelNumber() const { return number_; }

template <typename LevelGenerator>
GamePhase Game<LevelGenerator>::GetPhase() const { return phase_; }

template <typename LevelGenerator>
const DifficultySettings& Game<LevelGenerator>::GetDifficulty() const {
	return difficulty_;
}

template <typename LevelGenerator>
void Game<LevelGenerator>::Advance() {
	for (;;) {
		switch (phase_) {
			case GamePhase::kBeginTurn:
				if (ResolveResult()) break;
				level_->ResetPlayerMoves();
				level_->GetPlayer()->Log(LogCategory::kGameInfo, "Начало хода");
				ability_used_ = false;
				if (difficulty_.Has(Modifier::kRandomStatus)) level_->AddRandomPlayerStatus();
				level_->UpdatePlayerStatusesStart();
				level_->UpdateVision();
				phase_ = GamePhase::kPlayerActions;
				break;
			case GamePhase::kPlayerActions:
				if (CanAct()) return;
				phase_ = GamePhase::kEndPlayerTurn;
				break;
			case GamePhase::kEndPlayerTurn:
				level_->UpdatePlayerStatusesEnd();
				level_->DeleteDeadRobots();
				if (level_->IsDefeat()) ResolveResult();
				else phase_ = GamePhase::kRankChoice;
				break;
			case GamePhase::kRankChoice:
				if (CanChooseRankReward()) return;
				while (level_->GetPlayer()->HasPendingRankUp()) level_->DiscardRankReward();
				if (!ResolveResult()) phase_ = GamePhase::kOtherRobots;
				break;
			case GamePhase::kOtherRobots:
				level_->ResetEnemyMoves();
				level_->EnemiesTurn();
				level_->DeleteDeadRobots();
				if (!ResolveResult()) {
					level_->RestoreEnergy();
					level_->NextTurn();
					phase_ = GamePhase::kBeginTurn;
				}
				break;
			case GamePhase::kNextLevel: {
				auto next_number = number_;
				if (next_number < std::numeric_limits<std::uint64_t>::max()) ++next_number;
				Level* next = generator_.CreateNext(
				    next_number, *level_, difficulty_.Has(Modifier::kKeepStatuses));
				next->BoostEnemyRanks(difficulty_.GetEnemyRankBonus());
				delete level_;
				level_ = next;
				number_ = next_number;
				level_->SetLogger(logger_, number_);
				level_->GetPlayer()->Log(LogCategory::kGameInfo, "Переход на уровень ", number_);
				phase_ = GamePhase::kBeginTurn;
				break;
			}
			case GamePhase::kVictory:
			case GamePhase::kDefeat:
				return;
		}
	}
}

template <typename LevelGenerator>
void Game<LevelGenerator>::PlayerCommand(CommandType command) {
	if (!CanAct()) {
		level_->GetPlayer()->Log(LogCategory::kGameError, "Команда движения или конца хода сейчас недоступна");
		return;
	}
	if (command == CommandType::kEndTurn) {
		level_->GetPlayer()->Log(LogCategory::kGameInfo, "Игрок завершил свои действия");
		phase_ = GamePhase::kEndPlayerTurn;
	} else if (command == CommandType::kUnknown) {
		level_->GetPlayer()->Log(LogCategory::kGameError, "Неизвестная игровая команда");
	} else {
		level_->PlayerTurn(command);
	}
}

template <typename LevelGenerator>
bool Game<LevelGenerator>::UseItem(int index) {
	if (CanAct()) return level_->UsePlayerItem(index);
	level_->GetPlayer()->Log(LogCategory::kGameError, "Предмет недоступен: робот не может действовать");
	return false;
}

template <typename LevelGenerator>
bool Game<LevelGenerator>::UseAbility(int index) {
	if (!CanUseAbility() || !level_->UsePlayerAbility(index)) return false;
	ability_used_ = true;
	return true;
}

template <typename LevelGenerator>
bool Game<LevelGenerator>::UseAbility(int index, int dx, int dy) {
	if (!CanUseAbility() || !level_->UsePlayerAbility(index, dx, dy)) return false;
	ability_used_ = true;
	return true;
}

template <typename LevelGenerator>
bool Game<LevelGenerator>::UnlockAbility(AbilityKind kind) {
	return phase_ == GamePhase::kRankChoice && level_->UnlockAbility(kind);
}

template <typename LevelGenerator>
bool Game<LevelGenerator>::UpgradeAbility(int index) {
	if (phase_ != GamePhase::kRankChoice) return false;
	if (!difficulty_.Has(Modifier::kNoUpgrades)) return level_->UpgradeAbility(index);
	level_->GetPlayer()->Log(LogCategory::kGameError, "Улучшение способности запрещено модификатором");
	return false;
}

template <typename LevelGenerator>
bool Game<LevelGenerator>::CanAct() const {
	const Robot& player = *level_->GetPlayer();
	return phase_ == GamePhase::kPlayerActions && player.GetAlive() && player.GetStepsLeft() > 0;
}

template <typename LevelGenerator>
bool Game<LevelGenerator>::CanChooseRankReward() const {
	return level_->GetPlayer()->HasPendingRankUp() &&
	       (!difficulty_.Has(Modifier::kNoUpgrades) || !level_->GetMissingAbilities().empty());
}

template <typename LevelGenerator>
bool Game<LevelGenerator>::CanUseAbility() const {
	if (!CanAct()) {
		level_->GetPlayer()->Log(LogCategory::kGameError, "Способность недоступна: робот не может действовать");
		return false;
	}
	if (ability_used_ && difficulty_.Has(Modifier::kOneAbility)) {
		level_->GetPlayer()->Log(LogCategory::kGameError, "Способность запрещена модификатором: лимит хода исчерпан");
		return false;
	}
	return true;
}

template <typename LevelGenerator>
bool Game<LevelGenerator>::ResolveResult() {
	if (level_->IsDefeat()) {
		phase_ = GamePhase::kDefeat;
		level_->GetPlayer()->Log(LogCategory::kGameInfo, "Поражение");
	} else if (level_->IsVictory()) {
		phase_ = generator_.HasNext(number_) ? GamePhase::kNextLevel : GamePhase::kVictory;
		if (phase_ == GamePhase::kVictory) {
			level_->GetPlayer()->Log(LogCategory::kGameInfo, "Победа в кампании");
		}
	} else {
		return false;
	}
	return true;
}
