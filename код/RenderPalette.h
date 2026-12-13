#ifndef GAME_RENDER_PALETTE_H_
#define GAME_RENDER_PALETTE_H_

#include <array>
#include <cstddef>
#include <string_view>
#include "RenderGlyph.h"

enum class ViewMode { kStandard, kEnemies, kWalls, kStatuses, kCount };
enum class RenderEntity {
	kPlayer, kAlly, kEnemy, kFloor, kRoughFloor, kWall, kStatus, kRoughStatus,
	kKnownWall, kHidden, kCount
};

inline constexpr std::array<std::string_view, static_cast<std::size_t>(ViewMode::kCount)>
    kViewNames{"Standart", "Enemies", "Walls", "Statuses"};

struct RenderPalette {
	std::array<std::array<RenderGlyph, static_cast<std::size_t>(RenderEntity::kCount)>,
	           kViewNames.size()> glyphs;
	std::array<RenderColor, kViewNames.size()> highlights;
};

#endif  // GAME_RENDER_PALETTE_H_
