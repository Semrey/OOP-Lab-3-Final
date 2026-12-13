#include "DefaultRenderStyle.h"

RenderPalette DefaultRenderStyle::GetPalette() const {
	constexpr std::array<RenderGlyph, static_cast<std::size_t>(RenderEntity::kCount)> glyphs{{
	    {'P', RenderColor::kGreen}, {'F', RenderColor::kYellow}, {'E', RenderColor::kRed},
	    {'.', RenderColor::kGray}, {',', RenderColor::kGray}, {'#', RenderColor::kWhite},
	    {'.', RenderColor::kOrange}, {',', RenderColor::kOrange}, {'#', RenderColor::kGray},
	    {' ', RenderColor::kNone},
	}};
	return {{glyphs, glyphs, glyphs, glyphs},
	        {RenderColor::kNone, RenderColor::kMagenta, RenderColor::kMagenta, RenderColor::kMagenta}};
}

std::string_view DefaultRenderStyle::GetError() const { return {}; }
