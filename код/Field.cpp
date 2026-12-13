#include "Field.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "RandomGenerator.h"
#include "StatusFactory.h"


#define MIN_WALL_CHANCE 0.05
#define MAX_WALL_CHANCE 0.30
#define SWAMP_CHANCE_BONUS 0.15
#define ITEM_PICKUP_CHANCE 0.10

constexpr double kTwoStatusesThreshold = 0.05;
constexpr double kOneStatusThreshold = 0.20;
constexpr int kMaxGenerationAttempts = 100;

Field::Field(int width, int height) : height_(height), width_(width) {
	if ((height < kMinSize || height > kMaxSize) ||
	    (width < kMinSize || width > kMaxSize)) {
		throw std::invalid_argument("Неверные размеры поля");
	}
	map_.resize(height);
	for (auto& row : map_) row.resize(width);
}

int Field::GetWidth() const { return width_; }

int Field::GetHeight() const { return height_; }

bool Field::IsInside(int x, int y) const {
	if ((0 <= x && x < GetWidth()) && (0 <= y && y < GetHeight())) {
		return true;
	} else {
		return false;
	}
}

Cell& Field::GetCell(int x, int y) {
	if (IsInside(x, y)) {
		return map_[y][x];
	} else {
		throw std::out_of_range("GetCell: неверные координаты");
	}
}

const Cell& Field::GetCell(int x, int y) const {
	if (IsInside(x, y)) {
		return map_[y][x];
	} else {
		throw std::out_of_range("GetCell: неверные координаты");
	}
}

std::array<int, 4> Field::GetNeighbors(int index) const {
	const int x = index % width_;
	const int y = index / width_;
	return {x > 0 ? index - 1 : -1,
	        x + 1 < width_ ? index + 1 : -1,
	        y > 0 ? index - width_ : -1,
	        y + 1 < height_ ? index + width_ : -1};
}

void Field::CollectFloor(int start, std::vector<bool>& visited,
                        std::vector<int>& component) const {
	component.clear();
	component.push_back(start);
	visited[start] = true;
	for (std::size_t next = 0; next < component.size(); ++next) {
		for (int neighbor : GetNeighbors(component[next])) {
			if (neighbor < 0 || visited[neighbor] ||
			    !GetCell(neighbor % width_, neighbor / width_).GetState()) {
				continue;
			}
			visited[neighbor] = true;
			component.push_back(neighbor);
		}
	}
}

bool Field::HasConnectedFloor() const {
	const int area = width_ * height_;
	std::vector<bool> visited(area);
	std::vector<int> component;
	for (int index = 0; index < area; ++index) {
		if (!GetCell(index % width_, index / width_).GetState()) continue;
		if (visited[index]) continue;
		if (!component.empty()) return false;
		CollectFloor(index, visited, component);
	}
	return !component.empty();
}

void Field::ConnectFloor() {
	const int area = width_ * height_;
	std::vector<bool> visited(area);
	std::vector<int> component;
	std::vector<int> largest;
	for (int index = 0; index < area; ++index) {
		if (visited[index] || !GetCell(index % width_, index / width_).GetState()) continue;
		CollectFloor(index, visited, component);
		if (component.size() > largest.size()) largest.swap(component);
	}

	std::vector<bool> connected(area);
	for (int index : largest) connected[index] = true;
	std::vector<int> outside;
	for (int index = 0; index < area; ++index) {
		if (visited[index] && !connected[index]) outside.push_back(index);
	}

	// Grow from the largest component, exchanging a wall for a floor cell
	// only when the frontier has to cross a wall.
	for (std::size_t next = 0; !outside.empty(); ++next) {
		const int index = largest[next];
		for (int neighbor : GetNeighbors(index)) {
			if (neighbor < 0 || connected[neighbor]) continue;
			Cell& cell = GetCell(neighbor % width_, neighbor / width_);
			if (!cell.GetState()) {
				const int donor = outside.back();
				std::swap(cell, GetCell(donor % width_, donor / width_));
				outside.pop_back();
			}
			largest.push_back(neighbor);
			connected[neighbor] = true;
			while (!outside.empty() && connected[outside.back()]) outside.pop_back();
			if (outside.empty()) break;
		}
	}
}


double Field::CalculateWallChance() const {
	double area = GetWidth() * GetHeight();
	double min_area = kMinSize * kMinSize;
	double max_area = kMaxSize * kMaxSize;
	double size_ratio = (area - min_area) / (max_area - min_area);
	return MIN_WALL_CHANCE + (MAX_WALL_CHANCE - MIN_WALL_CHANCE) * size_ratio;
}

IStatus* Field::CreateRandomItemStatus() {
	constexpr StatusKind items[] = {StatusKind::kMedkit, StatusKind::kEnergyCell, StatusKind::kAttackBoost};
	return StatusFactory{}.Create(items[RandomGenerator::Int(0, static_cast<int>(std::size(items)) - 1)]);
}

int Field::RandomGeneration(long long robot_count, int target_status_cells) {
	if (robot_count < 1) {
		throw std::invalid_argument("Для игры нужен хотя бы один робот");
	}
	if (robot_count > width_ * height_ / kMinPassableCellsPerRobot) {
		throw std::invalid_argument("Недостаточно клеток: на каждого робота нужно пять проходимых клеток");
	}
	const int required = static_cast<int>(robot_count) * kMinPassableCellsPerRobot;
	const double wall_chance = CalculateWallChance();
	const double swamp_chance = wall_chance + SWAMP_CHANCE_BONUS;

	Field candidate(width_, height_);
	for (int attempt = 0; attempt < kMaxGenerationAttempts; ++attempt) {
		int passable = 0;

		for (int y = 0; y < GetHeight(); ++y) {
			for (int x = 0; x < GetWidth(); ++x) {
				Cell& cell = candidate.GetCell(x, y);
				cell.ClearStatuses();
				bool is_passable = RandomGenerator::Probability() >= wall_chance;
				cell.SetState(is_passable);
				cell.SetDifficulty(kNormalDifficulty);
				if (!is_passable) continue;
				++passable;
				if (RandomGenerator::Probability() < swamp_chance) {
					cell.SetDifficulty(kRoughDifficulty);
				}

				const double status_roll = RandomGenerator::Probability();

				if (status_roll < kTwoStatusesThreshold) {
					cell.AddStatus(StatusFactory{}.CreateRandom());
					cell.AddStatus(StatusFactory{}.CreateRandom());
				} else if (status_roll < kOneStatusThreshold) {
					cell.AddStatus(StatusFactory{}.CreateRandom());
				}

				if (cell.GetStatusesCount() < Cell::kMaxStatuses &&
				    RandomGenerator::Probability() < ITEM_PICKUP_CHANCE) {
					cell.AddStatus(CreateRandomItemStatus());
				}
			}
		}
		if (passable >= required && passable >= target_status_cells) {
			if (!candidate.HasConnectedFloor()) {
				if (attempt + 1 < kMaxGenerationAttempts) continue;
				candidate.ConnectFloor();
			}
			std::vector<Cell*> marked;
			std::vector<Cell*> empty;
			for (auto& row : candidate.map_) {
				for (Cell& cell : row) {
					if (!cell.GetState()) continue;
					if (cell.GetStatusesCount() > 0) marked.push_back(&cell);
					else empty.push_back(&cell);
				}
			}
			int count = static_cast<int>(marked.size());
			if (target_status_cells >= 0 && target_status_cells != count) {
				const bool adding = target_status_cells > count;
				auto& candidates = adding ? empty : marked;
				RandomGenerator::Shuffle(candidates.begin(), candidates.end());
				for (int i = 0; i < std::abs(target_status_cells - count); ++i) {
					if (adding) candidates[i]->AddStatus(StatusFactory{}.CreateRandom());
					else candidates[i]->ClearStatuses();
				}
				count = target_status_cells;
			}
			map_.swap(candidate.map_);
			return count;
		}
	}
	throw std::runtime_error("Не удалось сгенерировать достаточно проходимых клеток за " +
	                         std::to_string(kMaxGenerationAttempts) + " попыток");
}
