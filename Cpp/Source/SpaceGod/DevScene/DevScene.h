#pragma once
// US-T1186: the Developer Scene. One asset of the catalogue (DevCatalog.h) alone in open space, played over and over with no
// HUD, no traffic, no saves and nothing else going on, so a ship, a laser or an explosion can be judged by itself.
//   SpaceGod.exe -DevScene=<asset id>   (any build; an empty or unknown id opens the first)
//   sg.DevScene [id] | list | stop | shots <dir> [id ...] [quit]
//   the dev menu (Shift+F1) > Developer Scene
// It has the keys while it runs: Left / Right the asset before or after, R again from the start, Space freeze, Up / Down
// faster or slower, L the list, H the caption, drag to orbit, wheel to zoom, Backspace the camera back, Esc leaves.
// docs/DeveloperScene.md.

#include "CoreMinimal.h"

namespace SpaceGod
{
	class UnitySpaceApp;
}

namespace SpaceGod::DevScene
{
	class DevScene final
	{
	public:
		/// Opens on the asset <paramref name="id"/> in a new game of its own.
		static void Open(const FString& id);

		/// Takes the stills of every asset (or of <paramref name="ids"/>) into <paramref name="dir"/> as <id>-<n>.png.
		static void Shoot(const FString& dir, const TArray<FString>& ids, bool quit);

		/// Running, or waiting for the game it asked for: no autosave, no tutorial, no pause on losing the focus.
		static bool Active();

		/// The game it was in has gone (a new one, the main menu).
		static void Abandon(UnitySpaceApp& app);

		/// The frame's real seconds as the game should see them: slowed, frozen, or held to a steady step for the stills.
		static float FrameSeconds(float real);

		/// Each frame from the app's Update. True while it has the keys (the caller idles the input).
		static bool Update(UnitySpaceApp& app, bool keysFree);
		static void Draw(UnitySpaceApp& app);
		static void DestroyOwnedTextures();

		/// How far the eye is from what it frames (scene units; 0: not staged), so the near plane never cuts a missile away.
		static double EyeDistance();
	};
}
