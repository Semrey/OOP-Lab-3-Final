#ifndef GAME_RENDER_GLYPH_H_
#define GAME_RENDER_GLYPH_H_

enum class RenderColor {
	kNone, kBlack, kRed, kGreen, kYellow, kBlue, kMagenta, kCyan, kWhite, kGray, kOrange
};

struct RenderGlyph {
	char symbol;
	RenderColor color;
};

#endif  // GAME_RENDER_GLYPH_H_
