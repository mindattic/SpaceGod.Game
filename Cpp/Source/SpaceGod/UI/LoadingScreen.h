#pragma once
// US-T993: what is on screen while a scene is being made.

namespace SpaceGod::UI
{
	/// <summary>
	/// The loading screen (US-T993): the game's name, a moving mark and one word, drawn by the engine's movie player on its own
	/// thread while the game thread builds the menu or a game (start-up, New Game, Load, back to the menu). It goes as soon as
	/// the scene is there; the fade in follows. Travel between places in a game never shows it. A scripted or headless run
	/// has none.
	/// </summary>
	class LoadingScreen
	{
	public:
		/// <summary>Once, as the module starts.</summary>
		static void Install();
	};
}
