#ifndef GAME_INVENTORY_STATE_H_
#define GAME_INVENTORY_STATE_H_

struct InventoryState {
	int medkits;
	int energy_cells;
	int attack_boosts;
	bool operator==(const InventoryState&) const = default;
};

#endif  // GAME_INVENTORY_STATE_H_
