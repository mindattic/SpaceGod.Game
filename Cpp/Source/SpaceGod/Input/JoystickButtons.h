#pragma once

// US-T1223: a joystick's or throttle's buttons and hats. The RawInput plugin gives its axes as keys but folds every stick's
// buttons into one set and a hat into an unlabelled axis, so these are read here from the same raw reports the plugin
// receives: each button by its HID number, each hat as four directions (a diagonal is two), per device (its USB vendor and
// product), so the stick's button 1 and the throttle's button 1 are two inputs. XInput pads are the pad's (Input/Gamepad.h).
//
// No Unreal headers here: only JoystickButtons.cpp touches the engine and Windows.

namespace SpaceGod::Input
{
	class JoystickDevice;

	class JoystickButtons final
	{
	public:
		/// <summary>Once a frame: the buttons and hats of every stick heard from, with the edges since the last call (a tap
		/// shorter than a frame has both). Everything is let go of while the game is not the window in front.</summary>
		static void Feed(JoystickDevice& stick);

		/// <summary>A stick was plugged in or out (ControllerWatch): held buttons are let go of and the devices read anew.</summary>
		static void Forget();
	};
}
