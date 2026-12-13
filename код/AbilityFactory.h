#ifndef GAME_ABILITY_FACTORY_H_
#define GAME_ABILITY_FACTORY_H_

#include "IAbility.h"

class AbilityFactory {
 public:
	IAbility* Create(AbilityKind kind) const;
	IAbility* Restore(const AbilityState& state) const;
};

#endif  // GAME_ABILITY_FACTORY_H_
