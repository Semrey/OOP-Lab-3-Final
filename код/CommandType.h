#ifndef GAME_COMMAND_TYPE_H_
#define GAME_COMMAND_TYPE_H_

#include <map>

enum class CommandType {
	kMoveUp, kMoveDown, kMoveLeft, kMoveRight,
	kAbility1, kAbility2, kAbility3, kAbility4,
	kInventory, kChangeView, kEndTurn, kExit, kSave, kLoad, kUnknown
};

using KeyBindings = std::map<CommandType, char>;

#endif  // GAME_COMMAND_TYPE_H_
