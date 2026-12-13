#ifndef GAME_DEFAULT_RENDER_STYLE_H_
#define GAME_DEFAULT_RENDER_STYLE_H_

#include "RenderPalette.h"

class DefaultRenderStyle {
 public:
	RenderPalette GetPalette() const;
	std::string_view GetError() const;
};

#endif  // GAME_DEFAULT_RENDER_STYLE_H_
