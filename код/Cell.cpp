#include "Cell.h"

#include <stdexcept>
#include "StatusFactory.h"

#include <algorithm>
#include "RandomGenerator.h"

#include "IStatus.h"

Cell::Cell(bool state, int difficulty)
    : state_(state), difficulty_(std::max(1, difficulty)), discovered_(false) {}

bool Cell::GetState() const { return state_; }

int Cell::GetDifficulty() const { return difficulty_; }

bool Cell::IsDiscovered() const { return discovered_; }

void Cell::SetState(bool new_state) {
	if (!new_state) ClearStatuses();
	else discovered_ = false;
	state_ = new_state;
}

void Cell::SetDifficulty(int new_difficulty) {
	difficulty_ = std::max(1, new_difficulty);
}

void Cell::SetDiscovered(bool value) { discovered_ = value && !state_; }

Cell::Cell(const CellState& state) : Cell(state.passable, state.difficulty) {
	if (state.difficulty < 1 || state.statuses.size() > kMaxStatuses ||
	    (state.passable && state.discovered) ||
	    (!state.passable && !state.statuses.empty())) {
		throw std::invalid_argument("Недопустимое состояние клетки");
	}
	discovered_ = state.discovered;
	for (const auto& status : state.statuses) AddStatus(StatusFactory{}.Restore(status));
}

CellState Cell::GetSnapshot() const {
	CellState state{state_, difficulty_, discovered_, {}};
	for (const auto* status : statuses_) state.statuses.push_back(status->GetState());
	return state;
}

Cell::~Cell() { ClearStatuses(); }

Cell::Cell(Cell&& other) noexcept = default;

Cell& Cell::operator=(Cell&& other) noexcept {
	if (this != &other) {
		ClearStatuses();
		state_ = other.state_;
		difficulty_ = other.difficulty_;
		discovered_ = other.discovered_;
		statuses_.swap(other.statuses_);
	}
	return *this;
}

void Cell::AddStatus(IStatus* status) {
	if (!status || std::find(statuses_.begin(), statuses_.end(), status) != statuses_.end()) {
		return;
	}
	if (!state_ || statuses_.size() == kMaxStatuses) {
		delete status;
		return;
	}
	try {
		statuses_.push_back(status);
	} catch (...) {
		delete status;
		throw;
	}
}

IStatus* Cell::RandomStatus() {
	if (statuses_.empty()) return nullptr;

	const int index = RandomGenerator::Int(0, GetStatusesCount() - 1);
	IStatus* status = statuses_[index];
	statuses_.erase(statuses_.begin() + index);
	return status;
}

int Cell::GetStatusesCount() const { return statuses_.size(); }

void Cell::ClearStatuses() {
	for (size_t i = 0; i < statuses_.size(); ++i) {
		delete statuses_[i];
	}
	statuses_.clear();
}
