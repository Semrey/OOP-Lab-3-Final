#include "Overload.h"

Overload::Overload() : is_active_(true) {}

Overload::Overload(bool active) : is_active_(active) {}

StatusState Overload::GetState() const {
	return {StatusKind::kOverload, 0, 0, is_active_};
}

std::string Overload::GetName() const {
	  return "Overload";
}

void Overload::OnApply(Robot&) {}

void Overload::OnTurnStart(Robot&) {}

void Overload::OnTurnEnd(Robot&) {
	  is_active_ = false;
}

bool Overload::CanMove() const {
	  return true;
}

bool Overload::CanUseAbility() const {
	  return !is_active_;
}

int Overload::ChangeDamage(int damage) {
	  return damage;
}

bool Overload::IsFinished() const {
	  return !is_active_;
}

void Overload::StackStatus(const IStatus&) {}
