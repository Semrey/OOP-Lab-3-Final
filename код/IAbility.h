#ifndef GAME_IABILITY_H_
#define GAME_IABILITY_H_

#include <string_view>
#include "AbilityState.h"

enum class AbilityTarget { kNone, kSelf, kNearbyRobots, kRobot, kCell };

class IAbility {
 public:
	virtual ~IAbility() = 0;

	virtual std::string_view GetName() const noexcept = 0;
	virtual AbilityTarget GetTarget() const noexcept = 0;
	virtual int GetEnergyCost() const = 0;
	virtual void Upgrade() = 0;
	virtual AbilityState GetState() const = 0;
};

inline IAbility::~IAbility() = default;

#endif  // GAME_IABILITY_H_
