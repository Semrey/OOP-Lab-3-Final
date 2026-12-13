#include "InputHandler.h"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <locale>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <cctype>
#include <cstdio>
#include <iostream>

#include <conio.h>
#include <io.h>
#define NOMINMAX
#include <windows.h>

const std::streambuf* const kStandardInputBuffer = std::cin.rdbuf();
#endif

constexpr struct {
	const char* name;
	CommandType command;
	char default_key;
} kCommands[] = {
    {"MoveUp", CommandType::kMoveUp, 'w'},
    {"MoveDown", CommandType::kMoveDown, 's'},
    {"MoveLeft", CommandType::kMoveLeft, 'a'},
    {"MoveRight", CommandType::kMoveRight, 'd'},
    {"Ability1", CommandType::kAbility1, '1'},
    {"Ability2", CommandType::kAbility2, '2'},
    {"Ability3", CommandType::kAbility3, '3'},
    {"Ability4", CommandType::kAbility4, '4'},
    {"Inventory", CommandType::kInventory, 'i'},
    {"ChangeView", CommandType::kChangeView, 'v'},
    {"EndTurn", CommandType::kEndTurn, 'e'},
    {"Exit", CommandType::kExit, 'q'},
    {"Save", CommandType::kSave, 'k'},
    {"Load", CommandType::kLoad, 'l'},
};

KeyBindings InputHandler::DefaultBindings() const {
	KeyBindings bindings;
	for (const auto& entry : kCommands) bindings.emplace(entry.command, entry.default_key);
	return bindings;
}
InputHandler::InputHandler(std::istream& input)
    : input_(input), bindings_(DefaultBindings()) {}

bool InputHandler::LoadControls(const char* path) {
	bindings_ = DefaultBindings();
	std::ifstream file(path);
	if (!file) {
		controls_error_ = "файл недоступен";
		return false;
	}
	controls_error_ = "некорректное или повторяющееся назначение клавиши";
	KeyBindings candidate;
	std::string keys;
	std::string line;
	while (std::getline(file, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		const auto separator = line.find('=');
		if (separator == line.npos || line.size() - separator != 2) return false;
		const char key = line.back();
		if (key < '!' || key > '~' || keys.find(key) != keys.npos) return false;
		const auto entry = std::find_if(std::begin(kCommands), std::end(kCommands),
		    [&](const auto& item) { return line.compare(0, separator, item.name) == 0; });
		if (entry == std::end(kCommands) || !candidate.emplace(entry->command, key).second) {
			return false;
		}
		keys.push_back(key);
	}
	if (!file.eof() || file.bad()) {
		controls_error_ = "ошибка чтения";
		return false;
	}
	if (candidate.size() != std::size(kCommands)) {
		controls_error_ = "неполный набор назначений";
		return false;
	}
	bindings_.swap(candidate);
	controls_error_ = nullptr;
	return true;
}

const char* InputHandler::GetControlsError() const noexcept { return controls_error_; }

const KeyBindings& InputHandler::GetBindings() const { return bindings_; }

bool InputHandler::UsesConsole() const {
#ifdef _WIN32
	if (&input_ != &std::cin || input_.rdbuf() != kStandardInputBuffer) return false;
	const int descriptor = _fileno(stdin);
	if (descriptor < 0) return false;
	const auto handle = reinterpret_cast<HANDLE>(_get_osfhandle(descriptor));
	DWORD mode;
	return GetConsoleMode(handle, &mode) != 0;
#else
	return false;
#endif
}

bool InputHandler::ReadCommand(CommandType& command) {
	char key;
#ifdef _WIN32
	if (UsesConsole()) {
		for (;;) {
			const int code = _getch();
			if (code == 0 || code == 224) {
				_getch();
				continue;
			}
			if (std::isspace(static_cast<unsigned char>(code))) continue;
			key = static_cast<char>(code);
			break;
		}
	} else
#endif
	if (!(input_ >> key)) {
		return false;
	}
	command = CommandType::kUnknown;
	for (const auto& [action, binding] : bindings_) {
		if (binding == key) {
			command = action;
			break;
		}
	}
	return true;
}

bool InputHandler::ReadChoiceToken(int maximum, int& choice, bool& valid,
                                   CommandType* menu_command, int minimum) {
	std::string token;
	if (UsesConsole()) {
		std::string line;
		do {
			if (!std::getline(input_, line)) return false;
		} while (line.find_first_not_of(" \t\r") == line.npos);
		std::istringstream choice_line(line);
		std::string extra;
		if (!(choice_line >> token) || choice_line >> extra) {
			valid = false;
			return true;
		}
	} else if (!(input_ >> token)) {
		return false;
	}
	if (menu_command && token.size() == 2 && token[0] == '/') {
		for (auto action : {CommandType::kSave, CommandType::kLoad, CommandType::kExit}) {
			if (token[1] == bindings_.at(action)) {
				*menu_command = action;
				valid = true;
				return true;
			}
		}
	}
	int parsed;
	valid = token.front() != '+' && ParseInteger(token, parsed) &&
	        parsed >= minimum && parsed <= maximum;
	if (valid) choice = parsed;
	return true;
}

bool InputHandler::ParseInteger(const std::string& token, int& value) const {
	std::istringstream number(token);
	number.imbue(std::locale::classic());
	return (number >> std::noskipws >> value) && number.eof();
}

bool InputHandler::ReadOffset(int& dx, int& dy) {
	std::string line;
	if (!std::getline(input_, line)) return false;
	if (line.find_first_not_of(" \t\r") == line.npos && !std::getline(input_, line)) {
		return false;
	}
	std::istringstream offsets(line);
	int x, y;
	std::string first, second;
	std::string extra;
	if (!(offsets >> first >> second) || offsets >> extra ||
	    !ParseInteger(first, x) || !ParseInteger(second, y)) return false;
	dx = x;
	dy = y;
	return true;
}
