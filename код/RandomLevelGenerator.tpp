template <std::uint64_t N>
void RandomLevelGenerator<N>::ValidateTerrain(const LevelState& level, std::uint64_t number) const {
	if (level.width != kWidth || level.height != kHeight) {
		throw std::invalid_argument("Размер поля не совпадает со случайной стратегией кампании");
	}
	Level::ValidateRobotCounts(level, kEnemies, kAllies);

	const StatusFactory factory;
	int passable = 0;
	for (const auto& cell : level.cells) {
		if (cell.passable) ++passable;
		if (cell.difficulty != Field::kNormalDifficulty &&
		    (!cell.passable || cell.difficulty != Field::kRoughDifficulty)) {
			throw std::invalid_argument("Недопустимая сложность клетки случайного уровня");
		}
		bool has_item = false;
		for (const auto& status : cell.statuses) {
			if (has_item || status != factory.GetInitialState(status.kind)) {
				throw std::invalid_argument("Недопустимый статус клетки случайного уровня");
			}
			// Generation appends at most one item, after the regular effects.
			has_item = status.kind == StatusKind::kMedkit || status.kind == StatusKind::kEnergyCell ||
			           status.kind == StatusKind::kAttackBoost;
		}
	}
	constexpr auto max_growth_steps = kStatusGrowthLimit / kStatusGrowth;
	const auto steps = number > 0 ? std::min<std::uint64_t>(number - 1, max_growth_steps) : 0;
	const int minimum_status_cells = static_cast<int>(steps) * kStatusGrowth;
	if (passable < (1 + kEnemies + kAllies) * Field::kMinPassableCellsPerRobot ||
	    level.initial_status_cells < minimum_status_cells) {
		throw std::invalid_argument("Поле или начальное число клеток со статусами не соответствует генерации");
	}
}

template <std::uint64_t N>
std::uint64_t RandomLevelGenerator<N>::GetLevelLimit() const { return N; }

template <std::uint64_t N>
bool RandomLevelGenerator<N>::HasNext(std::uint64_t current) const { return N == 0 || current < N; }

template <std::uint64_t N>
Level* RandomLevelGenerator<N>::CreateFirst(AbilityKind ability) const {
	return new Level(kWidth, kHeight, kEnemies, kAllies, ability);
}

template <std::uint64_t N>
Level* RandomLevelGenerator<N>::CreateNext(std::uint64_t number, Level& previous,
                                          bool keep_statuses) const {
	const int count = previous.GetInitialStatusCells();
	const int target = std::max(count, std::min(count + kStatusGrowth, kStatusGrowthLimit));
	const int rank = static_cast<int>(
	    std::min<std::uint64_t>(number, Robot::kMaxStartingRank));
	return new Level(previous, kEnemies, kAllies, rank, target, keep_statuses);
}
