template <typename Style>
StyledRenderer<Style>::StyledRenderer(std::ostream& out, const Style& style)
    : Renderer(out, style.GetPalette()) {
	if (!style.GetError().empty()) ShowRenderFallback(style.GetError());
}
