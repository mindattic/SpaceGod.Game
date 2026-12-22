#pragma once
// US-T1221: what a satellite in the player's hands does down its boresight, all of it only on what lies in its beam
// (<see cref="Satellite.Covers"/>):
//   sweep  its sensors reach several times as far and see finer, for the picture of whoever sits in it;
//   relay  what it senses goes to the power that holds the world below, whose patrols act on it;
//   jam    every ship and craft in a fight there shoots worse, whichever side it is on.
//
// Only a held satellite works, so the Bench, which holds none, never runs this.

#include "Cs/Cs.h"
#include "Sensors/Sensors.h"

namespace SpaceGod::Core
{
	class RangeSetting;
	class Satellite;
	class World;

	class SPACEGODCORE_API SatelliteWork final
	{
	public:
		/// <summary>Its sensors' reach at a one-unit signature, km, and how finely they resolve.</summary>
		static constexpr double RangeKm = 2e5;
		static constexpr double Resolution = 1.5;

		static const cs::Ref<RangeSetting>& SweepRange();
		static const cs::Ref<RangeSetting>& SweepResolution();
		static const cs::Ref<RangeSetting>& JamRangeKm();
		static const cs::Ref<RangeSetting>& JamAccuracy();

		static SensorSuite Suite() { return SensorSuite(RangeKm, Resolution); }
		/// <summary>The same while it sweeps, down its beam.</summary>
		static SensorSuite SweepSuite();

		/// <summary>The power a relay reports to: the owner of the biggest settlement at its world, or null.</summary>
		static cs::Ref<Faction> Listener(const cs::Ref<World>& world, const cs::Ref<Satellite>& s);

		/// <summary>Each held satellite's relay or jamming, once an update.</summary>
		static void Advance(const cs::Ref<World>& world, double jd);
	};
}
