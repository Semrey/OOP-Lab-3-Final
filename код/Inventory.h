#ifndef GAME_INVENTORY_H_
#define GAME_INVENTORY_H_

#include <string>
#include "InventoryState.h"

class Robot;

enum class ItemType {
	kMedkit,
	kEnergyCell,
	kAttackBoost
};

class Inventory {
 public:
	static constexpr int kItemCount = static_cast<int>(ItemType::kAttackBoost) + 1;
	Inventory();
	explicit Inventory(const InventoryState& state);
	InventoryState GetState() const;

	bool AddItem(ItemType type, int count = 1);
	bool UseItem(int index, Robot& robot);

	int GetCount(ItemType type) const;
	int GetUsedSlots() const;
	int GetCapacity() const;
	std::string GetItemName(ItemType type) const;

 private:
	int medkit_count_;
	int energy_cell_count_;
	int attack_boost_count_;
	int capacity_;
};

#endif  // GAME_INVENTORY_H_
