#ifndef GAME_ABILITY_MANAGER_H_
#define GAME_ABILITY_MANAGER_H_

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "IAbility.h"

class MoveControl;
class Robot;

class AbilityManager {
 public:
	static constexpr int kMaxAbilities = 4;
	AbilityManager() = default;
	explicit AbilityManager(const std::vector<AbilityState>& states);
	std::vector<AbilityState> GetState() const;
	~AbilityManager();

	AbilityManager(const AbilityManager&) = delete;
	AbilityManager& operator=(const AbilityManager&) = delete;

	// Takes ownership of a new object, including if adding it fails.
	void AddAbility(IAbility* ability);
	int GetAbilityCount() const;
	bool HasAbility(const std::string& name) const;
	void UpgradeAbility(int index);
	const IAbility* GetAbility(int index) const;
	AbilityTarget GetTarget(int index) const;
	bool UseAbility(Robot& user, int index);
	bool UseAbility(Robot& user, int index, const std::vector<Robot*>& robots);
	bool UseAbility(Robot& user, int index, Robot& target);
	bool UseAbility(Robot& user, int index, std::pair<int, int> target,
	                const MoveControl& move_control);

 private:
	IAbility* GetMutableAbility(int index);
	template <typename Ability, typename... Args>
	bool Apply(Robot& user, int index, const char* target,
	           std::optional<std::pair<int, int>> target_position, Args&... args);
	std::vector<IAbility*> abilities_;
};

#endif  // GAME_ABILITY_MANAGER_H_
