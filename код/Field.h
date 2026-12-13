#ifndef GAME_FIELD_H_
#define GAME_FIELD_H_

#include <array>
#include <vector>

#include "Cell.h"

class IStatus;

class Field {
 public:
	static constexpr int kMinSize = 5;
	static constexpr int kMaxSize = 50;
	static constexpr int kMinPassableCellsPerRobot = 5;
	static constexpr int kNormalDifficulty = 1;
	static constexpr int kRoughDifficulty = 2;
	Field(int width, int height);
	Field(const Field&) = delete;
	Field& operator=(const Field&) = delete;

	int GetWidth() const;
	int GetHeight() const;
	bool IsInside(int x, int y) const;
	Cell& GetCell(int x, int y);
	const Cell& GetCell(int x, int y) const;
	bool HasConnectedFloor() const;
	double CalculateWallChance() const;
	int RandomGeneration(long long robot_count, int target_status_cells = -1);

 private:
	std::array<int, 4> GetNeighbors(int index) const;
	void CollectFloor(int start, std::vector<bool>& visited,
	                  std::vector<int>& component) const;
	void ConnectFloor();
	IStatus* CreateRandomItemStatus();

	int height_;
	int width_;
	std::vector<std::vector<Cell>> map_;
};
#endif  // GAME_FIELD_H_
