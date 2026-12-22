#pragma once
// Not a C# file (US-T1215): the whole trip to a port, reckoned end to end for each way of making it.

#include "Cs/Cs.h"
#include "DVec3.h"

namespace SpaceGod::Core
{
	class Galaxy;
	class RangeSetting;
	class Settlement;
	class Ship;
	class StarSystem;

	/// <summary>How a trip is made. The jump gates join the systems for the first two; under FTL the hull goes itself.</summary>
	enum class TripWay : int
	{
		/// <summary>The cruise drive all the way across each system.</summary>
		Cruise,
		/// <summary>The hyperlanes where they run, the cruise drive to their ramps and from the last one.</summary>
		Lanes,
		/// <summary>The hull's own FTL drive to the far star, then the cruise drive in.</summary>
		Ftl,
	};

	/// <summary>What a trip takes, as far as is known from here.</summary>
	struct SPACEGODCORE_API TripReckoning
	{
		double Days = 0, FuelTonnes = 0, Toll = 0;
		int Gates = 0, Lanes = 0;

		/// <summary>Why it cannot be flown now, or empty.</summary>
		cs::String Refusal;
	};

	class SPACEGODCORE_API TripPlan final
	{
	public:
		/// <summary>How quickly the autopilot takes a hull up clear of a world's gravity well, s.</summary>
		static const cs::Ref<RangeSetting>& ClimbS();

		/// <summary>How many times it tries a leg that is broken off before it gives the helm back.</summary>
		static const cs::Ref<RangeSetting>& Tries();

		static cs::String WayName(TripWay way);

		/// <summary>
		/// Reckons the trip of <paramref name="ship"/>, at <paramref name="fromKm"/> (heliocentric) in <paramref name="here"/>, to
		/// <paramref name="port"/> in <paramref name="to"/> (null: a port not known yet, taken as at the inmost gate). A system
		/// nobody runs yet has no lanes to reckon by: the cruise drive is taken there.
		/// </summary>
		static TripReckoning Estimate(const cs::Ref<Galaxy>& galaxy, const cs::Ref<StarSystem>& here, const cs::Ref<Ship>& ship, DVec3 fromKm,
			const cs::Ref<StarSystem>& to, const cs::Ref<Settlement>& port, TripWay way, double jd);
	};
}
