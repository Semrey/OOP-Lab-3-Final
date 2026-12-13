#include "FileRenderStyle.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

#include "DefaultRenderStyle.h"

constexpr std::array<std::string_view, static_cast<std::size_t>(RenderEntity::kCount)>
    kEntities{"Player", "Ally", "Enemy", "Floor", "RoughFloor", "Wall", "Status",
              "RoughStatus", "KnownWall", "Hidden"};
constexpr std::string_view kColors[] = {"None", "Black", "Red", "Green", "Yellow",
    "Blue", "Magenta", "Cyan", "White", "Gray", "Orange"};

FileRenderStyle::FileRenderStyle(const char* path)
    : palette_(DefaultRenderStyle{}.GetPalette()) {
	try {
		std::ifstream input(path);
		if (!input) throw std::runtime_error("файл недоступен");
		constexpr auto kHighlight = kEntities.size();
		std::array<std::array<bool, kHighlight + 1>, kViewNames.size()> seen{};
		RenderPalette candidate{};
		std::string line;
		int line_number = 0;
		while (std::getline(input, line)) {
			++line_number;
			std::istringstream row(line);
			std::string mode, entity, symbol, color, extra;
			if (!(row >> mode) || mode.starts_with("//")) continue;
			const auto mode_it = std::find(kViewNames.begin(), kViewNames.end(), mode);
			if (mode_it == kViewNames.end() || !(row >> entity)) {
				throw std::runtime_error("неверный режим или запись в строке " +
				                         std::to_string(line_number));
			}
			const auto mode_index = static_cast<std::size_t>(mode_it - kViewNames.begin());
			const bool highlight = entity == "Highlight";
			const auto entity_it = std::find(kEntities.begin(), kEntities.end(), entity);
			const auto index = static_cast<std::size_t>(entity_it - kEntities.begin());
			const bool known_entity = highlight || entity_it != kEntities.end();
			const bool new_entry = known_entity && !seen[mode_index][index];
			const bool has_fields = new_entry && (highlight || (row >> symbol)) && (row >> color);
			if (!has_fields || row >> extra) {
				throw std::runtime_error("неверная или повторная запись в строке " +
				                         std::to_string(line_number));
			}
			const auto color_it = std::find(std::begin(kColors), std::end(kColors), color);
			const bool valid_symbol = highlight || symbol == "Space" ||
			    (symbol.size() == 1 && symbol[0] >= '!' && symbol[0] <= '~');
			if (color_it == std::end(kColors) || !valid_symbol) {
				throw std::runtime_error("недопустимый символ или цвет в строке " +
				                         std::to_string(line_number));
			}
			const auto value = static_cast<RenderColor>(color_it - std::begin(kColors));
			if (highlight) candidate.highlights[mode_index] = value;
			else candidate.glyphs[mode_index][index] = {symbol == "Space" ? ' ' : symbol[0], value};
			seen[mode_index][index] = true;
		}
		if (input.bad() || !input.eof()) throw std::runtime_error("ошибка чтения");
		for (const auto& mode : seen) {
			if (std::find(mode.begin(), mode.end(), false) != mode.end()) {
				throw std::runtime_error("неполный набор записей");
			}
		}
		palette_ = candidate;
	} catch (const std::runtime_error& error) {
		error_ = error.what();
	}
}

const RenderPalette& FileRenderStyle::GetPalette() const { return palette_; }

std::string_view FileRenderStyle::GetError() const { return error_; }
