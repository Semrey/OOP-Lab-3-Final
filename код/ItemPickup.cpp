#include "ItemPickup.h"

#include <limits>

#include <algorithm>

#include "Robot.h"

ItemPickup::ItemPickup(ItemType item_type)
    : item_type_(item_type), item_count_(1), collected_(false) {}

ItemPickup::ItemPickup(ItemType item_type, int count, bool collected) : item_type_(item_type), item_count_(count), collected_(collected) {}

StatusState ItemPickup::GetState() const {
	StatusKind kind = StatusKind::kMedkit;
	switch (item_type_) {
		case ItemType::kMedkit: break;
		case ItemType::kEnergyCell: kind = StatusKind::kEnergyCell; break;
		case ItemType::kAttackBoost: kind = StatusKind::kAttackBoost; break;
	}
	return {kind, item_count_, 0, collected_};
}

std::string ItemPickup::GetName() const {
	switch (item_type_) {
		case ItemType::kMedkit:
			return "ItemPickup_Medkit";
		case ItemType::kEnergyCell:
			return "ItemPickup_EnergyCell";
		case ItemType::kAttackBoost:
			return "ItemPickup_AttackBoost";
	}

	return "ItemPickup";
}

void ItemPickup::OnApply(Robot& target) { TryCollect(target); }

void ItemPickup::OnTurnStart(Robot& target) {
	if (!collected_) TryCollect(target);
}

void ItemPickup::TryCollect(Robot& target) {
	if (!target.IsPlayer()) {
		collected_ = true;
		return;
	}

	Inventory& inventory = target.GetInventory();
	const int free_slots = inventory.GetCapacity() - inventory.GetUsedSlots();
	const int items_to_add = std::min(item_count_, free_slots);

	if (items_to_add > 0 && inventory.AddItem(item_type_, items_to_add)) {
		item_count_ -= items_to_add;
	}

	collected_ = (item_count_ == 0);
}

void ItemPickup::OnTurnEnd(Robot&) {}

bool ItemPickup::CanMove() const { return true; }

bool ItemPickup::CanUseAbility() const { return true; }

int ItemPickup::ChangeDamage(int damage) { return damage; }

bool ItemPickup::IsFinished() const { return collected_; }

void ItemPickup::StackStatus(const IStatus&) {
	if (item_count_ < std::numeric_limits<int>::max()) ++item_count_;
}
