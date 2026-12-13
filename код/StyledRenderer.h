#ifndef GAME_STYLED_RENDERER_H_
#define GAME_STYLED_RENDERER_H_

#include "Renderer.h"

template <typename Style>
class StyledRenderer final : public Renderer {
 public:
	explicit StyledRenderer(std::ostream& out, const Style& style = Style{});
};

#include "StyledRenderer.tpp"

#endif  // GAME_STYLED_RENDERER_H_
