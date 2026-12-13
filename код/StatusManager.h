#ifndef GAME_STATUS_MANAGER_H_
#define GAME_STATUS_MANAGER_H_

#include <vector>

#include "IStatus.h"

class Robot;

class StatusManager {
 public:
	StatusManager() = default;
	explicit StatusManager(const std::vector<StatusState>& states);
	std::vector<StatusState> GetState() const;
	~StatusManager();
	void Clear() noexcept;

	StatusManager(const StatusManager&) = delete;
	StatusManager& operator=(const StatusManager&) = delete;

	void AddStatus(IStatus* status, Robot& target);
	void UpdateStatusesStart(Robot& target);
	void UpdateStatusesEnd(Robot& target);

	bool CanMove() const;
	bool CanUseAbility() const;
	int ChangeDamage(int damage) const;

 private:
	std::vector<IStatus*> statuses_;

	void RemoveFinishedStatuses();
};

#endif  // GAME_STATUS_MANAGER_H_
