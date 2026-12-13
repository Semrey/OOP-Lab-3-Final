#include "Inventory.h"

#include <algorithm>
#include <stdexcept>

#include "Robot.h"

constexpr int kInventoryCapacity = 8;
constexpr int kMedkitHealing = 30;
constexpr int kEnergyCellRestore = 30;
constexpr int kAttackBoostValue = 15;
constexpr int kAttackBoostDuration = 3;

Inventory::Inventory()
    : medkit_count_(0),
      energy_cell_count_(0),
      attack_boost_count_(0),
      capacity_(kInventoryCapacity) {}

Inventory::Inventory(const InventoryState& state) : Inventory() {
	const long long used = 1LL * state.medkits + state.energy_cells + state.attack_boosts;
	if (state.medkits < 0 || state.energy_cells < 0 || state.attack_boosts < 0 ||
	    used > capacity_) {
		throw std::invalid_argument("Недопустимое состояние инвентаря");
	}
	medkit_count_ = state.medkits;
	energy_cell_count_ = state.energy_cells;
	attack_boost_count_ = state.attack_boosts;
}

InventoryState Inventory::GetState() const {
	return {medkit_count_, energy_cell_count_, attack_boost_count_};
}

bool Inventory::AddItem(ItemType type, int count) {
	if (count <= 0 || count > capacity_ - GetUsedSlots()) return false;

	switch (type) {
		case ItemType::kMedkit:
			medkit_count_ += count;
			return true;
		case ItemType::kEnergyCell:
			energy_cell_count_ += count;
			return true;
		case ItemType::kAttackBoost:
			attack_boost_count_ += count;
			return true;
	}

	return false;
}

bool Inventory::UseItem(int index, Robot& robot) {
	const auto refuse = [&](const char* reason) {
		robot.Log(LogCategory::kGameError, "Предмет не использован: ", reason);
		return false;
	};
	if (!robot.GetAlive()) return refuse("робот погиб");

	if (index == 0) {
		if (medkit_count_ == 0) return refuse("нет аптечек");
		if (robot.GetHealth() >= robot.GetMaxHealth()) return refuse("здоровье уже полное");
		robot.Heal(kMedkitHealing);
		--medkit_count_;
		robot.Log(LogCategory::kGameInfo, "Использована аптечка");
		return true;
	}

	if (index == 1) {
		if (energy_cell_count_ == 0) return refuse("нет энергобатарей");
		if (robot.GetEnergy() >= robot.GetMaxEnergy()) return refuse("энергия уже полная");
		const int energy = robot.GetEnergy();
		robot.SetEnergy(energy + std::min(kEnergyCellRestore, robot.GetMaxEnergy() - energy));
		--energy_cell_count_;
		robot.Log(LogCategory::kGameInfo, "Использована энергобатарея");
		return true;
	}

	if (index == 2) {
		if (attack_boost_count_ == 0) return refuse("нет усилителей атаки");

		robot.ApplyAttackBoost(kAttackBoostValue, kAttackBoostDuration);
		--attack_boost_count_;
		robot.Log(LogCategory::kGameInfo, "Использован усилитель атаки");
		return true;
	}

	return refuse("неверный номер предмета");
}

int Inventory::GetCount(ItemType type) const {
	switch (type) {
		case ItemType::kMedkit:
			return medkit_count_;
		case ItemType::kEnergyCell:
			return energy_cell_count_;
		case ItemType::kAttackBoost:
			return attack_boost_count_;
	}

	return 0;
}

int Inventory::GetUsedSlots() const {
	return medkit_count_ + energy_cell_count_ + attack_boost_count_;
}

int Inventory::GetCapacity() const { return capacity_; }

std::string Inventory::GetItemName(ItemType type) const {
	switch (type) {
		case ItemType::kMedkit:
			return "Аптечка (+" + std::to_string(kMedkitHealing) + " HP)";
		case ItemType::kEnergyCell:
			return "Энергобатарея (+" + std::to_string(kEnergyCellRestore) + " EN)";
		case ItemType::kAttackBoost:
			return "Усилитель атаки (+" + std::to_string(kAttackBoostValue) + " на " +
			       std::to_string(kAttackBoostDuration) + " хода)";
	}

	return "Неизвестный предмет";
}
