#include "FixedLevelGenerator.h"

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <string>

FixedLevelGenerator::FixedLevelGenerator(const char* path) {
	std::ifstream input(path);
	if (!input) throw std::runtime_error(std::string("Не удалось открыть ") + path);
	int count;
	if (!(input >> count) || count < 1 || count > kMaxLevels) {
		throw std::runtime_error("levels.txt: число уровней должно быть от 1 до " + std::to_string(kMaxLevels));
	}
	maps_.reserve(count);
	for (int i = 0; i < count; ++i) {
		try {
			auto map = ReadMap(input);
			ValidateMap(map);
			maps_.push_back(std::move(map));
		} catch (const std::invalid_argument& error) {
			throw std::runtime_error("levels.txt, уровень " + std::to_string(i + 1) +
			                         ": " + error.what());
		}
	}
	input >> std::ws;
	if (!input.eof() || input.bad()) {
		throw std::runtime_error("levels.txt: лишние данные или ошибка чтения");
	}
}

FixedLevelGenerator::FixedLevelGenerator(std::vector<MapDefinition> maps)
    : maps_(std::move(maps)) {
	if (maps_.empty() || maps_.size() > kMaxLevels) {
		throw std::invalid_argument("Недопустимое число фиксированных уровней");
	}
	for (const auto& map : maps_) ValidateMap(map);
}

const std::vector<FixedLevelGenerator::MapDefinition>& FixedLevelGenerator::GetDefinitions() const {
	return maps_;
}

std::uint64_t FixedLevelGenerator::GetLevelLimit() const { return maps_.size(); }

FixedLevelGenerator::MapDefinition FixedLevelGenerator::ReadMap(std::istream& input) const {
	MapDefinition map{};
	if (!(input >> map.width >> map.height) ||
	    map.width < Field::kMinSize || map.width > Field::kMaxSize ||
	    map.height < Field::kMinSize || map.height > Field::kMaxSize) {
		throw std::invalid_argument("неверные размеры поля");
	}
	const int area = map.width * map.height;
	map.cells.reserve(area);
	for (int y = 0; y < map.height; ++y) {
		std::string row;
		if (!(input >> row) || row.size() != static_cast<std::size_t>(map.width) ||
		    row.find_first_not_of("#.,") != std::string::npos) {
			throw std::invalid_argument("неверная строка карты");
		}
		for (char terrain : row) map.cells.push_back({terrain, {}});
	}

	int count;
	if (!(input >> count) || count < 0 || count > area) {
		throw std::invalid_argument("неверное количество записей статусов");
	}
	for (int i = 0; i < count; ++i) {
		int x, y, effects;
		if (!(input >> x >> y >> effects) || x < 0 || x >= map.width ||
		    y < 0 || y >= map.height || effects < 1 || effects > Cell::kMaxStatuses) {
			throw std::invalid_argument("неверная клетка или количество статусов");
		}
		auto& statuses = map.cells[y * map.width + x].statuses;
		if (!statuses.empty()) throw std::invalid_argument("повтор клетки со статусами");
		for (int j = 0; j < effects; ++j) statuses.push_back(ReadStatus(input));
	}

	if (!(input >> map.player_x >> map.player_y)) {
		throw std::invalid_argument("неверная стартовая позиция игрока");
	}
	if (!(input >> count) || count < 1 || count >= area) {
		throw std::invalid_argument("неверное количество роботов");
	}
	for (int i = 0; i < count; ++i) {
		RobotDefinition robot{};
		std::string side;
		if (!(input >> side >> robot.x >> robot.y >> robot.rank) ||
		    (side != "Enemy" && side != "Ally")) {
			throw std::invalid_argument("неверная запись робота");
		}
		robot.ally = side == "Ally";
		robot.ability = ReadAbility(input);
		map.robots.push_back(robot);
	}
	return map;
}

void FixedLevelGenerator::ValidateMap(const MapDefinition& map) const {
	if (map.width < Field::kMinSize || map.width > Field::kMaxSize ||
	    map.height < Field::kMinSize || map.height > Field::kMaxSize) {
		throw std::invalid_argument("неверные размеры поля");
	}
	const auto area = static_cast<std::size_t>(map.width * map.height);
	if (map.cells.size() != area || map.robots.empty() || map.robots.size() >= area) {
		throw std::invalid_argument("неверное количество клеток или роботов");
	}
	for (const auto& cell : map.cells) {
		if ((cell.terrain != '#' && cell.terrain != '.' && cell.terrain != ',') ||
		    cell.statuses.size() > Cell::kMaxStatuses || (cell.terrain == '#' && !cell.statuses.empty())) {
			throw std::invalid_argument("неверная клетка или количество статусов");
		}
		for (auto status : cell.statuses) {
			if (status < StatusKind::kBurn || status > StatusKind::kAttackBoost) {
				throw std::invalid_argument("неизвестный тип статуса");
			}
		}
	}
	const auto passable = [&map](int x, int y) {
		return x >= 0 && x < map.width && y >= 0 && y < map.height &&
		       map.cells[y * map.width + x].terrain != '#';
	};
	if (!passable(map.player_x, map.player_y)) {
		throw std::invalid_argument("неверная стартовая позиция игрока");
	}
	std::vector<bool> occupied(area);
	occupied[map.player_y * map.width + map.player_x] = true;
	bool has_enemy = false;
	for (const auto& robot : map.robots) {
		if (!passable(robot.x, robot.y) || robot.rank < 1 || robot.rank > Robot::kMaxStartingRank) {
			throw std::invalid_argument("неверная позиция или ранг робота");
		}
		if (robot.ability != AbilityKind::kHeal && robot.ability != AbilityKind::kTeleportation) {
			throw std::invalid_argument("неизвестная или недоступная способность робота");
		}
		const int index = robot.y * map.width + robot.x;
		if (occupied[index]) throw std::invalid_argument("позиции роботов пересекаются");
		occupied[index] = true;
		has_enemy = has_enemy || !robot.ally;
	}
	if (!has_enemy) throw std::invalid_argument("на уровне должен быть противник");
}

void FixedLevelGenerator::ValidateTerrain(const LevelState& level, std::uint64_t number) const {
	if (number == 0 || number > maps_.size()) {
		throw std::invalid_argument("Некорректный номер фиксированного уровня");
	}
	const auto& map = maps_[number - 1];
	if (map.width != level.width || map.height != level.height ||
	    map.cells.size() != level.cells.size()) {
		throw std::invalid_argument("Размер поля не совпадает с фиксированной картой");
	}
	const StatusFactory factory;
	int initial_status_cells = 0;
	for (std::size_t i = 0; i < level.cells.size(); ++i) {
		const auto& original = map.cells[i];
		const char terrain = original.terrain;
		if (level.cells[i].passable != (terrain != '#') ||
		    level.cells[i].difficulty != (terrain == ',' ? Field::kRoughDifficulty : Field::kNormalDifficulty)) {
			throw std::invalid_argument("Проходимость или сложность клетки не совпадает с картой");
		}
		if (!original.statuses.empty()) ++initial_status_cells;
		// Taking an effect only erases it from the cell. The others retain their order.
		auto next = original.statuses.begin();
		for (const auto& status : level.cells[i].statuses) {
			next = std::find(next, original.statuses.end(), status.kind);
			if (next == original.statuses.end() || status != factory.GetInitialState(*next)) {
				throw std::invalid_argument("Статус клетки не совпадает с фиксированной картой");
			}
			++next;
		}
	}
	if (level.initial_status_cells != initial_status_cells) {
		throw std::invalid_argument("Начальное число клеток со статусами не совпадает с картой");
	}
	const auto allies = std::count_if(map.robots.begin(), map.robots.end(),
	                                  [](const auto& robot) { return robot.ally; });
	Level::ValidateRobotCounts(level, static_cast<int>(map.robots.size() - allies), static_cast<int>(allies));
}

StatusKind FixedLevelGenerator::ReadStatus(std::istream& input) const {
	std::string name;
	input >> name;
	if (name == "Burn") return StatusKind::kBurn;
	if (name == "Slow") return StatusKind::kSlow;
	if (name == "Overload") return StatusKind::kOverload;
	if (name == "Shield") return StatusKind::kShield;
	if (name == "Medkit") return StatusKind::kMedkit;
	if (name == "EnergyCell") return StatusKind::kEnergyCell;
	if (name == "AttackBoost") return StatusKind::kAttackBoost;
	throw std::invalid_argument("неизвестный или пропущенный тип статуса");
}

AbilityKind FixedLevelGenerator::ReadAbility(std::istream& input) const {
	std::string name;
	input >> name;
	if (name == "Heal") return AbilityKind::kHeal;
	if (name == "Teleportation") return AbilityKind::kTeleportation;
	throw std::invalid_argument("неизвестная или пропущенная способность робота");
}

bool FixedLevelGenerator::HasNext(std::uint64_t current) const {
	return current < maps_.size();
}

Level* FixedLevelGenerator::CreateFirst(AbilityKind ability) const {
	return new Level(*this, 0, ability);
}

Level* FixedLevelGenerator::CreateNext(std::uint64_t number, Level& previous,
                                       bool keep_statuses) const {
	return new Level(*this, number - 1, AbilityKind::kRoundHit, &previous, keep_statuses);
}
