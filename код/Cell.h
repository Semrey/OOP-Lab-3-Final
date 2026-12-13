#ifndef GAME_CELL_H_
#define GAME_CELL_H_

#include <vector>

#include "IStatus.h"
#include "CellState.h"

class Cell {
 public:
	static constexpr int kMaxStatuses = 2;
	Cell(bool state = true, int difficulty = 1);
	explicit Cell(const CellState& state);
	CellState GetSnapshot() const;
	~Cell();
	Cell(const Cell&) = delete;
	Cell& operator=(const Cell&) = delete;
	Cell(Cell&& other) noexcept;
	Cell& operator=(Cell&& other) noexcept;

	bool GetState() const;
	int GetDifficulty() const;
	bool IsDiscovered() const;

	void SetState(bool new_state);
	void SetDifficulty(int new_difficulty);
	void SetDiscovered(bool value);

	// Takes ownership of a new object, including if adding it fails.
	void AddStatus(IStatus* status);
	IStatus* RandomStatus();
	int GetStatusesCount() const;
	void ClearStatuses();

 private:
	bool state_;
	int difficulty_;
	bool discovered_;
	std::vector<IStatus*> statuses_;
};

#endif  // GAME_CELL_H_
