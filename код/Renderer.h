#ifndef GAME_RENDERER_H_
#define GAME_RENDERER_H_

#include <ostream>
#include <cstdint>

#include "Level.h"
#include "CommandType.h"
#include "DifficultySettings.h"
#include "RenderPalette.h"

class Renderer {
 public:
	explicit Renderer(std::ostream& out);
	void Render(const Level& game, std::uint64_t level_number) const;
	void ShowStartingAbilities() const;
	void ShowTurnPrompt(const KeyBindings& keys) const;
	void ShowControlsFallback() const;
	void ShowMainMenu(bool logging_available) const;
	void ShowLoggingSettings(const ILogger& logger) const;
	void ShowLogWriteError() const;
	void ShowFileResult(bool saving, const char* error) const;
	void ShowLegacySaveNotice() const;
	void ShowRankCommands(const KeyBindings& keys) const;
	void ShowCampaignModes() const;
	void ShowDifficultyMenu() const;
	void ShowDifficulty(const DifficultySettings& difficulty) const;
	void ShowError(const char* message) const;
	void ShowInvalidLaunchOptions() const;
	void ShowGameResult(bool victory) const;
	void ShowItemPrompt() const;
	void ShowItemResult(bool used) const;
	void ShowMissingSlot() const;
	void ShowOffsetPrompt() const;
	void ShowInvalidOffset() const;
	void ShowAbilityResult(bool used) const;
	void ShowRankPrompt() const;
	void ShowNewAbilities(const std::vector<AbilityKind>& options) const;
	void ShowUpgradeOptions(const Robot& player) const;
	void ShowInvalidChoice() const;
	void ShowRankResult(bool learned) const;
	void ChangeMode();

 protected:
	Renderer(std::ostream& out, const RenderPalette& palette);
	void ShowRenderFallback(std::string_view error) const;

 private:
	void DrawColor(RenderColor color, bool background) const;
	void DrawCell(RenderEntity entity, bool highlighted) const;
	void DrawBorder(int width) const;
	void DrawInventory(const Inventory& inventory) const;
	void DrawAbilityOption(int number, AbilityKind kind) const;
	std::ostream& out_;
	const RenderPalette palette_;
	std::size_t view_mode_ = 0;
};

#endif  // GAME_RENDERER_H_
