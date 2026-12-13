#ifndef GAME_STATUS_FACTORY_H_
#define GAME_STATUS_FACTORY_H_

#include "IStatus.h"

class StatusFactory {
 public:
	IStatus* Create(StatusKind kind) const;
	StatusState GetInitialState(StatusKind kind) const;
	IStatus* CreateRandom() const;
	IStatus* Restore(const StatusState& state) const;
};

#endif  // GAME_STATUS_FACTORY_H_
