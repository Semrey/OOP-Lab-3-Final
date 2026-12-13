#ifndef GAME_FILE_RENDER_STYLE_H_
#define GAME_FILE_RENDER_STYLE_H_

#include <string>
#include <string_view>

#include "RenderPalette.h"

class FileRenderStyle {
 public:
	explicit FileRenderStyle(const char* path = "render.txt");
	const RenderPalette& GetPalette() const;
	std::string_view GetError() const;

 private:
	RenderPalette palette_;
	std::string error_;
};

#endif  // GAME_FILE_RENDER_STYLE_H_
