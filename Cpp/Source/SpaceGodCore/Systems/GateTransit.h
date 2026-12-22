#pragma once
// Port of Assets/UnitySpace/Core/Systems/GateTransit.cs (US-T17).

#include "Cs/Cs.h"
#include "DVec3.h"

namespace SpaceGod::Core
{
	class JumpGate;
	class RangeSetting;
	class Ship;
	class World;

	/// <summary>
	/// A piloted ship's crossing between two of the independent per-system simulations, at once (AI
	/// traffic crosses the same way but spends time in the gate; see <see cref="InterstellarTraffic"/>).
	/// Each system runs its own <see cref="World"/> (own bodies, factions, economy, war) with nothing
	/// shared between them, and every ship's id is a fixed index into its own fleet's list (ids are
	/// never reused or shuffled -- a destroyed hull stays in place, see <see cref="Ship.Destroyed"/>).
	/// The hull itself goes, the same object (U.SPC-T453), never a copy: <see cref="Fleet.LetGo"/> takes
	/// it out of the origin fleet's list, leaving a gone marker (<see cref="Ship.Tombstone"/>) in its old
	/// slot so no other id there moves, and <see cref="Fleet.Receive"/> takes it into the destination
	/// fleet's list, parked at the far gate -- the same ship carrying on, not a lookalike. Anything it was
	/// mid-way through at home (a trade route, a patrol, a hyperlane ride) meant nothing there either,
	/// built from body indices that belong to a different catalogue entirely, so <see cref="Ship.ResetForArrival"/>
	/// clears it: the hull arrives a free agent, able to wander and dock same as any independent ship
	/// (see <see cref="World.AddFreeShips"/>).
	/// </summary>
	class SPACEGODCORE_API GateTransit
	{
	public:
		/// <summary>
		/// Sends <paramref name="ship"/> through <paramref name="gate"/> if it is close enough and the
		/// gate is paired (whether it is open to the ship is the caller's check, see <see cref="GateLink.Open"/>):
		/// takes it out of <paramref name="origin"/> and hands back the same hull, now living in the destination
		/// system's fleet. Returns false (no-op, <paramref name="arrived"/> null) otherwise.
		/// </summary>
		static bool TryPerform(const cs::Ref<JumpGate>& gate, DVec3 shipHelioKm, const cs::Ref<Ship>& ship, const cs::Ref<World>& origin, double jd, cs::Ref<Ship>& arrived);

		/// <summary>What a gate charges the player's hull per light-year, as a share of a lane's toll on its mass (US-T1193).</summary>
		static const cs::Ref<RangeSetting>& TollPerLy();

		/// <summary>The toll for <paramref name="ship"/> through <paramref name="gate"/> with the player at the helm, credits (US-T1193):
		/// by its mass and the light-years, and on freight aboard the markup any trader pays. A warship crosses free.</summary>
		static double Toll(const cs::Ref<JumpGate>& gate, const cs::Ref<Ship>& ship);

		/// <summary>Takes the toll from the player, half to the owner of each end (US-T1193); returns what was charged.</summary>
		static double PayToll(const cs::Ref<JumpGate>& gate, const cs::Ref<Ship>& ship, const cs::Ref<World>& origin);
	};
}
