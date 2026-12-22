#pragma once
// US-T1229: flying a hull into a berth by hand: how near the slot it is, and when the port's tractors take it in.

#include "Cs/Cs.h"
#include "DVec3.h"

namespace SpaceGod::Core
{
	class RangeSetting;

	/// <summary>Where a hull is against the place it is to be brought to rest in (km, km/s, degrees).</summary>
	struct BerthFix
	{
		/// <summary>Still to go along the way in (below 0: past it), and how far off that line.</summary>
		double Along = 0;
		double Off = 0;
		/// <summary>Its nose off the way in.</summary>
		double NoseDeg = 0;
		/// <summary>Its speed against the station, and how much of it is closing.</summary>
		double Speed = 0;
		double Closing = 0;
	};

	/// <summary>
	/// The approach to a berth (US-T1229), as the flight decks bring craft in (<see cref="FlightDecks"/>): inside
	/// <see cref="GuideKm"/> of a station that will have the hull, traffic control holds the hull with the station and marks
	/// the way into a free berth. In at the slot, lined up and slow, tractors take it the last of the way.
	/// </summary>
	class SPACEGODCORE_API BerthGuide final
	{
	public:
		/// <summary>The tractors take a hull this near its slot along the way in, and this far off the line.</summary>
		static constexpr double CatchKm = 0.35;
		static constexpr double WidthKm = 0.2;
		static constexpr double NoseDeg = 30;
		/// <summary>How long they take to bring it to rest, seconds.</summary>
		static constexpr double HaulSeconds = 4;
		/// <summary>Leaving, it must get this far from the slot before it is guided in again.</summary>
		static constexpr double ClearKm = 2;
		/// <summary>Guidance is dropped this much further out than it is taken up.</summary>
		static constexpr double LetGo = 1.2;

		/// <summary>How far out guidance starts, km.</summary>
		static const cs::Ref<RangeSetting>& GuideKm();
		/// <summary>The fastest a hull may come in, m/s.</summary>
		static const cs::Ref<RangeSetting>& SpeedLimit();

		/// <summary><paramref name="rel"/> is the hull from its place of rest, <paramref name="in"/> the way in,
		/// <paramref name="vel"/> its velocity against the station.</summary>
		static BerthFix Fix(DVec3 rel, DVec3 in, DVec3 nose, DVec3 vel);

		static bool Caught(const BerthFix& fix);

		/// <summary>The pilot's line: how far, how far off, how fast, and the one thing to put right first.</summary>
		static cs::String Line(const cs::String& place, const BerthFix& fix);
	};
}
