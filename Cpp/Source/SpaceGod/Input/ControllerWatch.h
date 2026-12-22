#pragma once

// US-T1199: a pad or a joystick unplugged in play. The pad's coming and going is Unreal's own (the platform's input device
// mapper says when one is lost); a joystick's is read off Windows' list of raw input devices about once a second, as the
// RawInput plugin says nothing when a stick goes. A device counts only once it has been used (a pad in the hand last, a
// stick with an axis moved), so a spare left plugged in never stops the game. UnitySpaceApp::Update opens the pause menu
// while one is Lost and closes it again when it is back.
//
// No Unreal headers here: only ControllerWatch.cpp touches the engine.

namespace SpaceGod::Input
{
	class ControllerWatch final
	{
	public:
		/// <summary>Once a frame, after the devices are fed.</summary>
		static void Update(float realSeconds);

		/// <summary>What was in use is unplugged now: "gamepad", "joystick", or null.</summary>
		static const char* Lost();

		/// <summary>The player goes on without it: nothing is lost until the next one goes.</summary>
		static void Forgive();

		/// <summary>How many joysticks Windows lists now (XInput pads left out; 0 off Windows).</summary>
		static int Joysticks();

		/// <summary>How often the joysticks are counted, seconds.</summary>
		static constexpr float CountEveryS = 1.0f;

	private:
		static inline bool padLost = false, stickLost = false, listening = false;
		static inline int sticks = -1, sticksWanted = 0;
		static inline float countIn = 0;
	};
}
