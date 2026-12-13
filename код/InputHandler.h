#ifndef GAME_INPUT_HANDLER_H_
#define GAME_INPUT_HANDLER_H_

#include <istream>
#include <string>

#include "CommandType.h"

class InputHandler {
 public:
	explicit InputHandler(std::istream& input);
	bool LoadControls(const char* path);
	const char* GetControlsError() const noexcept;
	const KeyBindings& GetBindings() const;
	bool ReadCommand(CommandType& command);
	bool ReadChoiceToken(int maximum, int& choice, bool& valid,
	                     CommandType* menu_command = nullptr, int minimum = 1);
	bool ReadOffset(int& dx, int& dy);

 private:
	bool UsesConsole() const;
	bool ParseInteger(const std::string& token, int& value) const;
	KeyBindings DefaultBindings() const;
	std::istream& input_;
	KeyBindings bindings_;
	const char* controls_error_ = nullptr;
};

#endif  // GAME_INPUT_HANDLER_H_
