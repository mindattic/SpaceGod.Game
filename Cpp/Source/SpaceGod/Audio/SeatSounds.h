#pragma once

namespace SpaceGod { class UnitySpaceApp; }

namespace SpaceGod::Audio
{
	/// US-T1226: the seats that fly no craft, heard: a mech's footfalls, its landing and its jump jets (the one held close in
	/// the ears, any other placed on its hull and fading with the mech heights to it), the repair torch of the worker or the
	/// ejected pilot held, and the energy of a possession crossing to the hull and coming back out. Synthesized, on the
	/// Effects bus, local to this machine: Poll only reads the app, as FlightSounds does (Audio/FlightSounds.h).
	namespace SeatSounds
	{
		/// Once a frame after the app's Update; null in a scene without the app, which stills every loop.
		void Poll(UnitySpaceApp* app);
	}
}
