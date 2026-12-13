#include "StatusManager.h"

#include <algorithm>
#include <cstddef>
#include <set>
#include <stdexcept>

#include "Robot.h"
#include "StatusFactory.h"

StatusManager::StatusManager(const std::vector<StatusState>& states)
    : StatusManager() {
	std::set<StatusKind> kinds;
	statuses_.reserve(states.size());
	for (const auto& state : states) {
		if (!kinds.insert(state.kind).second) {
			throw std::invalid_argument("Повтор статуса робота");
		}
		statuses_.push_back(StatusFactory{}.Restore(state));
	}
}

std::vector<StatusState> StatusManager::GetState() const {
	std::vector<StatusState> states;
	states.reserve(statuses_.size());
	for (const auto* status : statuses_) states.push_back(status->GetState());
	return states;
}

StatusManager::~StatusManager() { Clear(); }

void StatusManager::Clear() noexcept {
	for (IStatus* status : statuses_) {
		delete status;
	}
	statuses_.clear();
}

void StatusManager::AddStatus(IStatus* status, Robot& target) {
	if (!status || std::find(statuses_.begin(), statuses_.end(), status) != statuses_.end()) {
		return;
	}

	try {
		status->OnApply(target);

		if (status->IsFinished()) {
			delete status;
			return;
		}

		for (std::size_t index = 0; index < statuses_.size(); ++index) {
			if (statuses_[index]->GetName() == status->GetName()) {
				statuses_[index]->StackStatus(*status);
				delete status;
				return;
			}
		}

		statuses_.push_back(status);
	} catch (...) {
		delete status;
		throw;
	}
}

void StatusManager::UpdateStatusesStart(Robot& target) {
	for (IStatus* status : statuses_) {
		status->OnTurnStart(target);
	}
	RemoveFinishedStatuses();
}

void StatusManager::UpdateStatusesEnd(Robot& target) {
	for (IStatus* status : statuses_) {
		status->OnTurnEnd(target);
	}
	RemoveFinishedStatuses();
}

bool StatusManager::CanMove() const {
	for (const IStatus* status : statuses_) {
		if (!status->CanMove()) return false;
	}
	return true;
}

bool StatusManager::CanUseAbility() const {
	for (const IStatus* status : statuses_) {
		if (!status->CanUseAbility()) return false;
	}
	return true;
}

int StatusManager::ChangeDamage(int damage) const {
	for (IStatus* status : statuses_) {
		damage = status->ChangeDamage(damage);
	}
	return damage;
}

void StatusManager::RemoveFinishedStatuses() {
	for (std::size_t index = 0; index < statuses_.size();) {
		if (statuses_[index]->IsFinished()) {
			delete statuses_[index];
			statuses_.erase(statuses_.begin() + index);
		} else {
			++index;
		}
	}
}
