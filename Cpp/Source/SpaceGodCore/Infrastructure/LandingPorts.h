#pragma once
// US-T1230: the ports on the ground, where each one's pad lies, and what a landing on it asks of the pilot.

#include "Cs/Cs.h"
#include "DVec3.h"

namespace SpaceGod::Core
{
	class DockingRing;
	class Infrastructure;
	class RangeSetting;
	class Settlement;
	class World;

	/// <summary>A port on the ground. <see cref="Site"/> is where it is on the turning world.</summary>
	struct LandingPort
	{
		cs::String Name;
		cs::Ref<SpaceGod::Core::Settlement> Settlement;
		cs::Ref<DockingRing> Site;
	};

	/// <summary>Where a hull is against a pad: km above it, km to its side, km/s against the ground.</summary>
	struct LandingFix
	{
		double Up = 0;
		double Off = 0;
		double Speed = 0;
	};

	/// <summary>
	/// Landing by hand (US-T1230). Each city under a docking ring has a pad; a colony, a mine or a haven known to the
	/// charts with no ring over it has one at a place of its own, the same in every game. A station has none: it is in orbit.
	/// </summary>
	class SPACEGODCORE_API LandingPorts final
	{
	public:
		/// <summary>Down on the pad: this near over it, and this near its middle.</summary>
		static constexpr double CatchKm = 0.3;
		static constexpr double PadKm = 0.8;
		static constexpr double SettleSeconds = 4;
		/// <summary>Lifting off, it must get this far from the pad before it is brought down again.</summary>
		static constexpr double ClearKm = 2;
		static constexpr double LetGo = 1.2;
		/// <summary>A pad placed by its settlement's name lies no nearer the poles than this.</summary>
		static constexpr double MaxLatDeg = 55;

		/// <summary>How far from a pad guidance starts, km.</summary>
		static const cs::Ref<RangeSetting>& GuideKm();
		/// <summary>The fastest a hull may touch down, m/s.</summary>
		static const cs::Ref<RangeSetting>& SpeedLimit();

		/// <summary>The ports on the ground at a body.</summary>
		static cs::List<LandingPort> At(const cs::Ref<World>& world, int body);

		/// <summary><paramref name="rel"/> is the hull from where it would rest on the pad, <paramref name="up"/> the
		/// pad's zenith, <paramref name="vel"/> the hull's velocity against the ground.</summary>
		static LandingFix Fix(DVec3 rel, DVec3 up, DVec3 vel);
		static bool Down(const LandingFix& fix);

		/// <summary>The pilot's line: how high, how far off, how fast, and the one thing to put right first.</summary>
		static cs::String Line(const cs::String& place, const LandingFix& fix);
	};
}
