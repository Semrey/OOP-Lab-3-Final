#include "Renderer.h"

#include "CampaignMode.h"
#include "DefaultRenderStyle.h"

#include <string>
#include <vector>

const std::string kReset = "\033[0m";
const std::string kBlackOnWhite = "\033[30;47m";


Renderer::Renderer(std::ostream& out)
    : Renderer(out, DefaultRenderStyle{}.GetPalette()) {}

Renderer::Renderer(std::ostream& out, const RenderPalette& palette)
    : out_(out), palette_(palette) {}

void Renderer::DrawColor(RenderColor color, bool background) const {
	if (color == RenderColor::kNone) return;
	if (color == RenderColor::kOrange) {
		out_ << (background ? "\033[48;5;208m" : "\033[38;5;208m");
		return;
	}
	constexpr int codes[] = {0, 30, 31, 32, 33, 34, 35, 36, 37, 90};
	out_ << "\033[" << codes[static_cast<std::size_t>(color)] + (background ? 10 : 0) << 'm';
}

void Renderer::DrawCell(RenderEntity entity, bool highlighted) const {
	const auto& glyph = palette_.glyphs[view_mode_][static_cast<std::size_t>(entity)];
	const auto background = highlighted ? palette_.highlights[view_mode_] : RenderColor::kNone;
	DrawColor(background, true);
	DrawColor(glyph.color, false);
	out_ << glyph.symbol;
	if (glyph.color != RenderColor::kNone || background != RenderColor::kNone) out_ << kReset;
}

void Renderer::ShowRenderFallback(std::string_view error) const {
	out_ << "Ошибка render.txt (" << error << "). Используется стандартная визуализация.\n";
}

void Renderer::DrawBorder(int width) const {
	out_ << '+';
	for (int x = 0; x < width; ++x) out_ << '-';
	out_ << "+\n";
}

void Renderer::DrawInventory(const Inventory& inventory) const {
	out_ << "Инвентарь [" << inventory.GetUsedSlots() << "/"
	    << inventory.GetCapacity() << "]\n";
	out_ << "  1. " << inventory.GetItemName(ItemType::kMedkit) << " x"
	    << inventory.GetCount(ItemType::kMedkit) << '\n';
	out_ << "  2. " << inventory.GetItemName(ItemType::kEnergyCell) << " x"
	    << inventory.GetCount(ItemType::kEnergyCell) << '\n';
	out_ << "  3. " << inventory.GetItemName(ItemType::kAttackBoost) << " x"
	    << inventory.GetCount(ItemType::kAttackBoost) << '\n';
}

void Renderer::ChangeMode() { view_mode_ = (view_mode_ + 1) % kViewNames.size(); }

void Renderer::Render(const Level& game, std::uint64_t level_number) const {
	const Field& field = game.GetField();
	const std::size_t robot_count = game.GetRobotCount();
	const Robot* player = game.GetPlayer();

	const int vision = player->GetVision();

	int life_enemies = 0;
	for (std::size_t i = 1; i < robot_count; ++i) {
		const Robot* robot = game.GetRobot(i);
		if (!robot->IsFriend() && robot->GetAlive()) ++life_enemies;
	}

	out_ << "\n\n\n";
	out_ << "Уровень кампании: " << level_number << '\n';
	out_ << kBlackOnWhite << "Ранг " << player->GetRank() << kReset << "\n"
	    << kBlackOnWhite << "HP " << player->GetHealth() << "/"
	    << player->GetMaxHealth() << "  EN " << player->GetEnergy() << "/"
	    << player->GetMaxEnergy() << "  Moves " << player->GetStepsLeft()
	    << "/" << player->GetSpeed() << "  Enemies " << life_enemies
	    << kReset << '\n';
	out_ << kBlackOnWhite << "Mode: " << kViewNames[view_mode_] << kReset << "\n";

	out_ << "Способности: ";
	if (player->GetAbilityCount() == 0) {
		out_ << "нет";
	} else {
		for (int i = 0; i < player->GetAbilityCount(); ++i) {
			const IAbility* ability = player->GetAbility(i);
			if (ability != nullptr) out_ << i + 1 << ". " << ability->GetName() << "  ";
		}
	}
	out_ << "\n";
	DrawInventory(game.GetPlayerInventory());

	DrawBorder(field.GetWidth());
	for (int y = 0; y < field.GetHeight(); ++y) {
		out_ << '|';
		for (int x = 0; x < field.GetWidth(); ++x) {
			const Robot* here = nullptr;
			for (std::size_t i = 0; i < robot_count; ++i) {
				const Robot* robot = game.GetRobot(i);
				if (robot->GetX() == x && robot->GetY() == y && robot->GetAlive()) {
					here = robot;
					break;
				}
			}

			const auto mode = static_cast<ViewMode>(view_mode_);
			const Cell& cell = field.GetCell(x, y);
			const bool visible = player->DistanceTo(x, y) <= vision;
			if (!visible) {
				const bool known = cell.IsDiscovered();
				DrawCell(known ? RenderEntity::kKnownWall : RenderEntity::kHidden,
				         known && mode == ViewMode::kWalls);
				continue;
			}

			const bool has_status = cell.GetStatusesCount() > 0;
			const bool is_enemy = here && !here->IsFriend();
			RenderEntity entity;
			if (here == player) {
				entity = RenderEntity::kPlayer;
			} else if (here) {
				entity = is_enemy ? RenderEntity::kEnemy : RenderEntity::kAlly;
			} else if (!cell.GetState()) {
				entity = RenderEntity::kWall;
			} else if (cell.GetDifficulty() > 1) {
				entity = has_status ? RenderEntity::kRoughStatus : RenderEntity::kRoughFloor;
			} else {
				entity = has_status ? RenderEntity::kStatus : RenderEntity::kFloor;
			}

			const bool highlighted = (mode == ViewMode::kEnemies && is_enemy) ||
			                         (mode == ViewMode::kWalls && !cell.GetState()) ||
			                         (mode == ViewMode::kStatuses && has_status);
			DrawCell(entity, highlighted);
		}
		out_ << "|\n";
	}
	DrawBorder(field.GetWidth());
	out_ << '\n';
}

void Renderer::DrawAbilityOption(int number, AbilityKind kind) const {
	out_ << number << " - ";
	switch (kind) {
		case AbilityKind::kRoundHit: out_ << "Круговой удар"; break;
		case AbilityKind::kRangeHit: out_ << "Дальний удар"; break;
		case AbilityKind::kHeal: out_ << "Лечение"; break;
		case AbilityKind::kTeleportation: out_ << "Телепортация"; break;
	}
	out_ << '\n';
}

void Renderer::ShowStartingAbilities() const {
	out_ << "Выберите стартовую способность:\n";
	DrawAbilityOption(1, AbilityKind::kRoundHit);
	DrawAbilityOption(2, AbilityKind::kRangeHit);
	DrawAbilityOption(3, AbilityKind::kHeal);
	DrawAbilityOption(4, AbilityKind::kTeleportation);
}

void Renderer::ShowTurnPrompt(const KeyBindings& keys) const {
	out_ << "Ход (вверх " << keys.at(CommandType::kMoveUp)
	     << ", вниз " << keys.at(CommandType::kMoveDown)
	     << ", влево " << keys.at(CommandType::kMoveLeft)
	     << ", вправо " << keys.at(CommandType::kMoveRight)
	     << "), слоты 1–" << AbilityManager::kMaxAbilities << ": " << keys.at(CommandType::kAbility1) << '/'
	     << keys.at(CommandType::kAbility2) << '/' << keys.at(CommandType::kAbility3)
	     << '/' << keys.at(CommandType::kAbility4)
	     << ", " << keys.at(CommandType::kInventory) << " - инвентарь, "
	     << keys.at(CommandType::kChangeView) << " - сменить вид, "
	     << keys.at(CommandType::kEndTurn) << " - конец хода, "
	     << keys.at(CommandType::kSave) << " - сохранить, "
	     << keys.at(CommandType::kLoad) << " - загрузить, "
	     << keys.at(CommandType::kExit) << " - в главное меню: " << std::flush;
}

void Renderer::ShowControlsFallback() const {
	out_ << "Не удалось прочитать назначения из controls.txt. Включено стандартное управление.\n";
}

void Renderer::ShowMainMenu(bool logging_available) const {
	out_ << "\nГлавное меню\n1 - Новая игра\n2 - Загрузить игру\n3 - Выход\n";
	if (logging_available) out_ << "4 - Настройки логирования\n";
}

void Renderer::ShowLoggingSettings(const ILogger& logger) const {
	constexpr const char* labels[] = {"Информация о программе", "Информация об игре",
	                                 "Ошибки программы", "Ошибки игры"};
	out_ << "Настройки логирования\n";
	for (int i = 0; i < kLogCategoryCount; ++i) {
		out_ << i + 1 << " - " << labels[i] << " ["
		     << (logger.IsEnabled(static_cast<LogCategory>(i)) ? "вкл" : "выкл") << "]\n";
	}
	out_ << kLogCategoryCount + 1 << " - Назад\n";
}

void Renderer::ShowLogWriteError() const {
	out_ << "Некоторые события не удалось записать в журнал.\n";
}

void Renderer::ShowFileResult(bool saving, const char* error) const {
	if (error) {
		out_ << (saving ? "Ошибка сохранения: " : "Ошибка загрузки: ") << error << '\n';
	} else {
		out_ << (saving ? "Игра сохранена.\n" : "Игра загружена.\n");
	}
}

void Renderer::ShowLegacySaveNotice() const {
	out_ << "Сохранение версии 1: состояние генератора случайных чисел не записано.\n";
}

void Renderer::ShowRankCommands(const KeyBindings& keys) const {
	out_ << '/' << keys.at(CommandType::kSave) << " - сохранить, /"
	     << keys.at(CommandType::kLoad) << " - загрузить, /"
	     << keys.at(CommandType::kExit) << " - в главное меню\n";
}

void Renderer::ShowCampaignModes() const {
	out_ << "Выберите кампанию:\n1 - Случайная (" << kRandomCampaignLevels << " уровней)\n"
	        "2 - Бесконечная\n3 - Фиксированная\n";
}

void Renderer::ShowDifficultyMenu() const {
	out_ << "Выберите сложность:\n1 - Лёгкая\n2 - Обычная\n"
	        "3 - Сложная\n4 - Экстремальная\n";
}

void Renderer::ShowDifficulty(const DifficultySettings& difficulty) const {
	constexpr const char* names[] = {"Лёгкая", "Обычная", "Сложная", "Экстремальная"};
	const int bonus = difficulty.GetEnemyRankBonus();
	out_ << "Сложность: " << names[bonus] << ", бонус к рангу врагов: +" << bonus << '\n';
	if (bonus == 0) {
		out_ << "Модификаторов нет.\n";
		return;
	}
	out_ << "Модификаторы:\n";
	if (difficulty.Has(Modifier::kOneAbility)) out_ << "- Одна способность за ход\n";
	if (difficulty.Has(Modifier::kRandomStatus)) out_ << "- Случайный статус каждый ход\n";
	if (difficulty.Has(Modifier::kKeepStatuses)) out_ << "- Статусы сохраняются между уровнями\n";
	if (difficulty.Has(Modifier::kNoUpgrades)) out_ << "- Улучшение способностей недоступно\n";
}

void Renderer::ShowError(const char* message) const {
	out_ << "Ошибка игры: " << message << '\n';
}

void Renderer::ShowInvalidLaunchOptions() const {
	ShowError("допустимые параметры запуска --render=file и --log=split");
}

void Renderer::ShowGameResult(bool victory) const {
	out_ << (victory ? "Победа!\n" : "Поражение...\n");
}

void Renderer::ShowItemPrompt() const {
	out_ << "Предмет: 1 - аптечка, 2 - энергобатарея, "
	        "3 - усилитель атаки, 0 - отмена: ";
}

void Renderer::ShowItemResult(bool used) const {
	out_ << (used ? "Предмет использован.\n" : "Нельзя использовать этот предмет сейчас.\n");
}

void Renderer::ShowMissingSlot() const {
	out_ << "У вас нет способности с таким номером.\n";
}

void Renderer::ShowOffsetPrompt() const {
	out_ << "Введите смещение по X и Y (например: 2 -1, 0 0 - отмена): ";
}

void Renderer::ShowInvalidOffset() const { out_ << "Некорректное смещение.\n"; }

void Renderer::ShowAbilityResult(bool used) const {
	out_ << (used ? "Способность применена.\n" : "Не удалось применить способность.\n");
}

void Renderer::ShowRankPrompt() const {
	out_ << "\n=== ПОВЫШЕНИЕ РАНГА! ===\n1. Получить новую способность\n"
	        "2. Улучшить существующую\nВыбор: ";
}

void Renderer::ShowNewAbilities(const std::vector<AbilityKind>& options) const {
	out_ << "Выберите новую способность:\n";
	for (int i = 0; i < static_cast<int>(options.size()); ++i) {
		DrawAbilityOption(i + 1, options[i]);
	}
}

void Renderer::ShowUpgradeOptions(const Robot& player) const {
	out_ << "Какую способность улучшить?\n";
	for (int i = 0; i < player.GetAbilityCount(); ++i) {
		out_ << i + 1 << " - " << player.GetAbility(i)->GetName() << '\n';
	}
}

void Renderer::ShowInvalidChoice() const { out_ << "Некорректный выбор. Повторите ввод.\n"; }

void Renderer::ShowRankResult(bool learned) const {
	out_ << (learned ? "Новая способность получена!\n\n" : "Способность обновлена!\n\n");
}
