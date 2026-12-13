#ifndef GAME_ITEM_PICKUP_H_
#define GAME_ITEM_PICKUP_H_

#include "IStatus.h"
#include "Inventory.h"

class ItemPickup : public IStatus {
 public:
	explicit ItemPickup(ItemType item_type);
	ItemPickup(ItemType item_type, int count, bool collected);

	StatusState GetState() const override;
	std::string GetName() const override;
	void OnApply(Robot& target) override;
	void OnTurnStart(Robot& target) override;
	void OnTurnEnd(Robot& target) override;
	bool CanMove() const override;
	bool CanUseAbility() const override;
	int ChangeDamage(int damage) override;
	bool IsFinished() const override;
	void StackStatus(const IStatus& incoming) override;

 private:
	ItemType item_type_;
	int item_count_;
	bool collected_;

	void TryCollect(Robot& target);
};

#endif  // GAME_ITEM_PICKUP_H_
