#include "SaveManager.h"

#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

#include "Game.h"
#include "RandomGenerator.h"
#include "RandomLevelGenerator.h"

constexpr int kLegacyFormatVersion = 1;
constexpr int kFormatVersion = 2;
constexpr int kTokenWidth = 32;
constexpr std::uintmax_t kMaxSaveBytes = 32 * 1024 * 1024;

SaveManager::SaveManager(std::filesystem::path path) : path_(std::move(path)) {}

void SaveManager::Check(std::istream& input, const char* expected) const {
	std::string token;
	if (!(input >> std::setw(kTokenWidth) >> token) || token != expected) {
		throw std::runtime_error(std::string("Ожидалась секция ") + expected);
	}
}

template <typename T>
void SaveManager::Read(std::istream& input, T& value) const {
	std::string token;
	if (!(input >> std::setw(kTokenWidth) >> token) || token.size() == kTokenWidth) {
		throw std::runtime_error("Отсутствующее или слишком длинное число");
	}
	std::istringstream number(token);
	number.imbue(std::locale::classic());
	if (token.front() == '+' ||
	    (token.front() == '-' && !std::numeric_limits<T>::is_signed) ||
	    !(number >> std::noskipws >> value) || !number.eof()) {
		throw std::runtime_error("Недопустимое число в сохранении");
	}
}

void SaveManager::Read(std::istream& input, bool& value) const {
	int number;
	Read(input, number);
	if (number != 0 && number != 1) throw std::runtime_error("Ожидался флаг 0 или 1");
	value = number == 1;
}

void SaveManager::Read(std::istream& input, CampaignMode& value) const {
	int number;
	Read(input, number);
	value = static_cast<CampaignMode>(number);
	if (value < CampaignMode::kRandom || value > CampaignMode::kFixed) {
		throw std::runtime_error("Неизвестный режим кампании");
	}
}

void SaveManager::Read(std::istream& input, GamePhase& value) const {
	int number;
	Read(input, number);
	value = static_cast<GamePhase>(number);
	if (value < GamePhase::kBeginTurn || value > GamePhase::kDefeat) {
		throw std::runtime_error("Неизвестная фаза игры");
	}
}

void SaveManager::Read(std::istream& input, AbilityKind& value) const {
	int number;
	Read(input, number);
	value = static_cast<AbilityKind>(number);
	if (value < AbilityKind::kRoundHit || value > AbilityKind::kTeleportation) {
		throw std::runtime_error("Неизвестный тип способности");
	}
}

void SaveManager::Read(std::istream& input, StatusKind& value) const {
	int number;
	Read(input, number);
	value = static_cast<StatusKind>(number);
	if (value < StatusKind::kBurn || value > StatusKind::kAttackBoost) {
		throw std::runtime_error("Неизвестный тип статуса");
	}
}

template <typename... Values>
void SaveManager::Read(std::istream& input, Values&... values) const {
	(Read(input, values), ...);
}

template <typename... Values>
void SaveManager::Write(std::ostream& output, Values... values) const {
	((output << values << ' '), ...);
	output << '\n';
}

std::size_t SaveManager::ReadCount(std::istream& input, std::size_t maximum) const {
	std::size_t count;
	Read(input, count);
	if (count > maximum) throw std::runtime_error("Превышен размер коллекции");
	return count;
}

std::size_t SaveManager::GetArea(int width, int height) const {
	if (width < Field::kMinSize || width > Field::kMaxSize ||
	    height < Field::kMinSize || height > Field::kMaxSize) {
		throw std::runtime_error("Неверные размеры поля в сохранении");
	}
	return static_cast<std::size_t>(width * height);
}

void SaveManager::WriteStatuses(std::ostream& output,
                                const std::vector<StatusState>& states) const {
	Write(output, states.size());
	for (const auto& status : states) {
		Write(output, static_cast<int>(status.kind), status.remaining, status.damage, status.flag);
	}
}

std::vector<StatusState> SaveManager::ReadStatuses(std::istream& input, std::size_t maximum) const {
	std::vector<StatusState> states(ReadCount(input, maximum));
	for (auto& status : states) {
		Read(input, status.kind, status.remaining, status.damage, status.flag);
	}
	return states;
}

void SaveManager::WriteRobot(std::ostream& output, const RobotState& r) const {
	Write(output, "ROBOT", r.max_health, r.max_energy, r.health, r.attack, r.energy,
	      r.experience, r.experience_to_rank, r.kill_experience, r.alive, r.is_friend,
	      r.is_player, r.rank, r.x, r.y, r.speed, r.steps_left, r.vision,
	      r.pending_rank_ups, r.attack_bonus, r.attack_boost_turns);
	Write(output, r.abilities.size());
	for (const auto& ability : r.abilities) {
		Write(output, static_cast<int>(ability.kind), ability.parameter);
	}
	WriteStatuses(output, r.statuses);
	Write(output, r.inventory.has_value());
	if (r.inventory) {
		Write(output, r.inventory->medkits, r.inventory->energy_cells, r.inventory->attack_boosts);
	}
}

RobotState SaveManager::ReadRobot(std::istream& input) const {
	Check(input, "ROBOT");
	RobotState r{};
	Read(input, r.max_health, r.max_energy, r.health, r.attack, r.energy,
	     r.experience, r.experience_to_rank, r.kill_experience, r.alive, r.is_friend,
	     r.is_player, r.rank, r.x, r.y, r.speed, r.steps_left, r.vision,
	     r.pending_rank_ups, r.attack_bonus, r.attack_boost_turns);
	r.abilities.resize(ReadCount(input, AbilityManager::kMaxAbilities));
	for (auto& ability : r.abilities) Read(input, ability.kind, ability.parameter);
	r.statuses = ReadStatuses(input, kStatusKindCount);
	bool inventory;
	Read(input, inventory);
	if (inventory) {
		auto& items = r.inventory.emplace();
		Read(input, items.medkits, items.energy_cells, items.attack_boosts);
	}
	return r;
}

void SaveManager::WriteLevel(std::ostream& output, const LevelState& level) const {
	Write(output, "LEVEL", level.width, level.height, level.turn, level.initial_status_cells);
	for (const auto& cell : level.cells) {
		Write(output, cell.passable, cell.difficulty, cell.discovered);
		WriteStatuses(output, cell.statuses);
	}
	Write(output, level.robots.size());
	for (const auto& robot : level.robots) WriteRobot(output, robot);
}

LevelState SaveManager::ReadLevel(std::istream& input) const {
	Check(input, "LEVEL");
	LevelState level{};
	Read(input, level.width, level.height, level.turn, level.initial_status_cells);
	const auto area = GetArea(level.width, level.height);
	level.cells.resize(area);
	for (auto& cell : level.cells) {
		Read(input, cell.passable, cell.difficulty, cell.discovered);
		cell.statuses = ReadStatuses(input, Cell::kMaxStatuses);
	}
	const auto count = ReadCount(input, area);
	level.robots.reserve(count);
	for (std::size_t i = 0; i < count; ++i) level.robots.push_back(ReadRobot(input));
	return level;
}

void SaveManager::WriteDefinitions(std::ostream& output, const IGame& game) const {
	const auto& fixed = dynamic_cast<const Game<FixedLevelGenerator>&>(game);
	const auto& maps = fixed.GetGenerator().GetDefinitions();
	Write(output, "MAPS", maps.size());
	for (const auto& map : maps) {
		Write(output, "MAP", map.width, map.height, map.player_x, map.player_y);
		for (const auto& cell : map.cells) {
			Write(output, static_cast<int>(cell.terrain), cell.statuses.size());
			for (auto kind : cell.statuses) Write(output, static_cast<int>(kind));
		}
		Write(output, map.robots.size());
		for (const auto& robot : map.robots) {
			Write(output, robot.x, robot.y, robot.rank, robot.ally, static_cast<int>(robot.ability));
		}
	}
}

std::vector<FixedLevelGenerator::MapDefinition> SaveManager::ReadDefinitions(
    std::istream& input) const {
	Check(input, "MAPS");
	std::vector<FixedLevelGenerator::MapDefinition> maps(ReadCount(input, FixedLevelGenerator::kMaxLevels));
	for (auto& map : maps) {
		Check(input, "MAP");
		Read(input, map.width, map.height, map.player_x, map.player_y);
		const auto area = GetArea(map.width, map.height);
		map.cells.resize(area);
		for (auto& cell : map.cells) {
			int terrain;
			Read(input, terrain);
			if (terrain != '#' && terrain != '.' && terrain != ',') {
				throw std::runtime_error("Неверный тип клетки фиксированной карты");
			}
			cell.terrain = static_cast<char>(terrain);
			cell.statuses.resize(ReadCount(input, Cell::kMaxStatuses));
			for (auto& kind : cell.statuses) Read(input, kind);
		}
		map.robots.resize(ReadCount(input, area - 1));
		for (auto& robot : map.robots) {
			Read(input, robot.x, robot.y, robot.rank, robot.ally, robot.ability);
		}
	}
	return maps;
}

std::mt19937 SaveManager::ReadRandomState(std::istream& input) const {
	Check(input, "RNG");
	std::string line;
	if (!std::getline(input, line)) {
		throw std::runtime_error("Не удалось прочитать состояние генератора");
	}

	std::istringstream encoded(line);
	encoded.imbue(std::locale::classic());
	for (std::size_t i = 0; i < std::mt19937::state_size; ++i) {
		std::mt19937::result_type word;
		Read(encoded, word);
		if (word > std::mt19937::max()) {
			throw std::runtime_error("Недопустимое число в состоянии генератора");
		}
	}
#ifdef __GLIBCXX__
	// libstdc++ also writes the position of the next word.
	std::size_t position;
	Read(encoded, position);
	if (position > std::mt19937::state_size) {
		throw std::runtime_error("Недопустимая позиция в состоянии генератора");
	}
#endif
	encoded >> std::ws;
	if (!encoded.eof() || encoded.bad()) {
		throw std::runtime_error("Лишние данные в секции RNG");
	}

	encoded.clear();
	encoded.seekg(0);
	std::mt19937 engine;
	if (!(encoded >> engine)) {
		throw std::runtime_error("Недопустимое состояние генератора");
	}
	// A full block of zero outputs represents a degenerate engine state.
	auto probe = engine;
	for (std::size_t i = 0; i < std::mt19937::state_size; ++i) {
		if (probe() != 0) return engine;
	}
	throw std::runtime_error("Вырожденное состояние генератора");
}

void SaveManager::Save(const IGame& game) const {
	const auto state = game.GetState();
	if (!game.CanSave()) throw std::invalid_argument("Недопустимая фаза сохранения");
	auto temporary = path_;
	temporary += ".tmp";
	if (std::filesystem::exists(std::filesystem::symlink_status(temporary))) {
		throw std::runtime_error("Временный файл сохранения уже существует");
	}
	try {
		std::ofstream output(temporary, std::ios::trunc | std::ios::binary);
		if (!output) throw std::runtime_error("Не удалось открыть временный файл сохранения");
		std::ostringstream rng;
		rng.imbue(std::locale::classic());
		rng << RandomGenerator::GetState();
		if (!rng) throw std::runtime_error("Не удалось записать состояние генератора");
		Write(output, "ROBOT_CAMPAIGN", kFormatVersion);
		output << "RNG " << rng.str() << '\n';
		Write(output, "GAME", static_cast<int>(state.mode), state.level_number, state.level_limit,
		      static_cast<int>(state.phase), state.ability_used, state.difficulty.enemy_rank_bonus,
		      state.difficulty.modifier_mask);
		WriteLevel(output, game.GetLevel().GetState());
		if (state.mode == CampaignMode::kFixed) WriteDefinitions(output, game);
		Write(output, "END");
		output.close();
		if (!output) throw std::runtime_error("Ошибка записи или закрытия сохранения");
		std::error_code error;
		std::filesystem::rename(temporary, path_, error);
		if (error) {
			throw std::runtime_error("Не удалось заменить файл сохранения");
		}
	} catch (...) {
		std::error_code ignored;
		std::filesystem::remove(temporary, ignored);
		throw;
	}
}

IGame* SaveManager::Load(bool* legacy_save) const {
	std::ifstream input(path_, std::ios::binary);
	if (!input) {
		std::error_code error;
		if (!std::filesystem::exists(path_, error) && !error) {
			throw std::runtime_error("Файл сохранения отсутствует");
		}
		throw std::runtime_error("Не удалось открыть файл сохранения");
	}
	if (std::filesystem::file_size(path_) > kMaxSaveBytes) {
		throw std::runtime_error("Файл сохранения слишком большой");
	}
	Check(input, "ROBOT_CAMPAIGN");
	int version;
	Read(input, version);
	if (version != kFormatVersion && version != kLegacyFormatVersion) {
		throw std::runtime_error("Неизвестная версия сохранения");
	}
	std::optional<std::mt19937> random_state;
	if (version == kFormatVersion) random_state = ReadRandomState(input);

	Check(input, "GAME");
	GameState state{};
	Read(input, state.mode, state.level_number, state.level_limit, state.phase,
	     state.ability_used, state.difficulty.enemy_rank_bonus, state.difficulty.modifier_mask);
	const LevelState snapshot = ReadLevel(input);
	Level::ValidateCampaignSnapshot(snapshot, state.phase == GamePhase::kPlayerActions);
	std::optional<FixedLevelGenerator> fixed;
	if (state.mode == CampaignMode::kFixed) {
		fixed.emplace(ReadDefinitions(input));
		fixed->ValidateTerrain(snapshot, state.level_number);
	} else {
		EndlessLevelGenerator{}.ValidateTerrain(snapshot, state.level_number);
	}
	Check(input, "END");
	input >> std::ws;
	if (!input.eof() || input.bad()) throw std::runtime_error("Лишние данные или ошибка чтения");
	input.clear();
	input.close();
	if (!input) throw std::runtime_error("Ошибка закрытия файла сохранения");

	const auto original_random_state = RandomGenerator::GetState();
	Level* level = nullptr;
	IGame* restored = nullptr;
	try {
		level = new Level(snapshot);
		switch (state.mode) {
			case CampaignMode::kRandom:
				restored = new Game<RandomLevelGenerator<kRandomCampaignLevels>>(state, {}, level);
				break;
			case CampaignMode::kEndless:
				restored = new Game<EndlessLevelGenerator>(state, {}, level);
				break;
			case CampaignMode::kFixed:
				restored = new Game<FixedLevelGenerator>(state, std::move(*fixed), level);
				break;
			default:
				throw std::runtime_error("Неизвестный режим кампании");
		}
		if (!restored->CanSave()) throw std::invalid_argument("Недопустимая фаза сохранения");
		RandomGenerator::SetState(random_state ? *random_state : original_random_state);
		if (legacy_save) *legacy_save = version == kLegacyFormatVersion;
		return restored;
	} catch (...) {
		delete restored;
		delete level;
		RandomGenerator::SetState(original_random_state);
		throw;
	}
}
